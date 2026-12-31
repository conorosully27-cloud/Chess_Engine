//! Engine 2's network recipe (7.3 / 8.x: scripts/nnue/train.py with
//! --king-buckets 4 --factorize --bucket-decay 1 --screlu --output-buckets 8
//! --wdl 0.4 --loss-power 2.5 --lr-end 0.01) on bullet.
//!
//!     cargo run -r --features cuda --bin train -- --data <shuffled.bin> --out <dir> [options]
//!
//! Options (defaults in brackets):
//!   --hidden N               hidden units per side [1536]
//!   --superbatches N         length of the run [200]
//!   --superbatch-positions N positions per superbatch [100000000]
//!   --batch N                batch size [16384]
//!   --lr X                   starting learning rate [0.001]
//!   --lr-end F               the learning rate ends at F x --lr, on a cosine [0.01]
//!   --wdl X                  weight of the game result in the target [0.4]
//!   --wdl-end X              slide the game-result weight linearly from --wdl to X over the run [= --wdl]
//!   --bucket-decay X         decoupled decay of the buckets' own first-layer weights [1.0]
//!   --threads N              data-loading threads [4]
//!   --save-rate N            checkpoint every N superbatches [10]
//!   --king-buckets N         4 or 8 (train.py's KING_MAPS) [4]
//!   --resume DIR             continue from a checkpoint directory (`<out>/e2-<N>`), at superbatch N + 1
//!   --init-from FILE         warm start: begin with the weights in FILE (bullet's weights.bin format,
//!                            from scripts/nnue/e2nn_to_bullet.py or a checkpoint's
//!                            optimiser_state/weights.bin), with a fresh optimiser and LR schedule;
//!                            for --arch pairwise, write it with e2nn_to_bullet.py --ft-only
//!   --arch plain|pairwise    the layers after the first [plain]:
//!                            plain     SCReLU units -> 8 output layers (network file version 3)
//!                            pairwise  clipped units, unit i x unit i + hidden/2 on each side ->
//!                                      16 -> 32 -> 1, clipped, one set per output bucket
//!                                      (network file version 4, src/nnue.cpp's extra layers)
//!
//! Each checkpoint `<out>/e2-<N>/raw.bin` holds the float weights; turn one
//! into an engine network file with scripts/nnue/bullet_to_e2nn.py.
//!
//! The network is the engine's (src/nnue.cpp): 768 inputs per side x 4 king
//! buckets (map below, mirrored when the side's own king is on files e-h),
//! a factoriser (768 shared rows added to every bucket's), `hidden` units
//! clipped to [0, 1] and squared, both sides concatenated side to move
//! first, 8 output layers chosen by piece count ((count - 2) / 4).
//! With --arch pairwise the units are clipped but not squared, each side's
//! first half is multiplied by its second half (hidden / 2 products a side),
//! and both sides' products go through 16 and 32 clipped units to the
//! output, each of the three layers one set per output bucket.
//! What train.py has that this does not: the moving average of the weights
//! (--ema, worth ~0.1% validation on CPU tests), and a validation loss
//! (bullet does not compute one yet: use diagnose.py on the exported nets).
use bullet::{
    game::{inputs::ChessBucketsMirrored, outputs::MaterialCount},
    nn::{
        InitSettings, Shape,
        optimiser::{AdamW, AdamWParams},
    },
    trainer::{
        save::SavedFormat,
        schedule::{TrainingSchedule, TrainingSteps, lr, wdl},
        settings::LocalSettings,
    },
    value::{ValueTrainerBuilder, loader::DirectSequentialDataLoader},
};

/// train.py's KING_MAPS[4], in bullet's 32-square layout (rank 1 first,
/// files a-d; e-h mirror a-d): castled-short corner, centre or long-castled,
/// the second rank, anywhere further up.
#[rustfmt::skip]
const KING_LAYOUT_4: [usize; 32] = [
    0, 0, 1, 1,
    2, 2, 2, 2,
    3, 3, 3, 3,
    3, 3, 3, 3,
    3, 3, 3, 3,
    3, 3, 3, 3,
    3, 3, 3, 3,
    3, 3, 3, 3,
];
/// train.py's KING_MAPS[8]: the corner, the centre, then rank 2 split the
/// same way, rank 3, rank 4, ranks 5-6 and ranks 7-8.
#[rustfmt::skip]
const KING_LAYOUT_8: [usize; 32] = [
    0, 0, 1, 1,
    2, 2, 3, 3,
    4, 4, 4, 4,
    5, 5, 5, 5,
    6, 6, 6, 6,
    6, 6, 6, 6,
    7, 7, 7, 7,
    7, 7, 7, 7,
];
const OUTPUT_BUCKETS: usize = 8;
/// train.py's --loss-power: the loss is |sigmoid(output) - target|^2.5
/// (bullet needs the loss as a plain function, so this is fixed here).
const LOSS_POWER: f32 = 2.5;

/// The engine adds a bias and up to 32 rows of weights in 16 bits (x255), so
/// a folded weight (own + shared) must stay below 32767 / (33 x 255) = 3.89.
const SHARED_CLIP: f32 = 1.98;
const OWN_CLIP: f32 = 1.9;

/// --arch pairwise: the engine's extra-layer sizes (src/nnue.cpp L1, L2)
/// and the limit on the first extra layer's weights, which the engine keeps
/// x256 in 16 bits and below 253 / 256 so its 32-bit sums cannot overflow.
const L1: usize = 16;
const L2: usize = 32;
const L1_CLIP: f32 = 0.98;

struct Args {
    data: Vec<String>,
    out: String,
    hidden: usize,
    superbatches: usize,
    superbatch_positions: usize,
    batch: usize,
    lr: f32,
    lr_end: f32,
    wdl: f32,
    wdl_end: Option<f32>,
    bucket_decay: f32,
    threads: usize,
    save_rate: usize,
    resume: Option<String>,
    king_buckets: usize,
    init_from: Option<String>,
    pairwise: bool,
}

fn parse() -> Args {
    let mut a = Args {
        data: vec![],
        out: String::new(),
        hidden: 1536,
        superbatches: 200,
        superbatch_positions: 100_000_000,
        batch: 16_384,
        lr: 0.001,
        lr_end: 0.01,
        wdl: 0.4,
        wdl_end: None,
        bucket_decay: 1.0,
        threads: 4,
        save_rate: 10,
        resume: None,
        king_buckets: 4,
        init_from: None,
        pairwise: false,
    };
    let args: Vec<String> = std::env::args().skip(1).collect();
    let mut i = 0;
    let value = |i: usize| -> String { args.get(i + 1).cloned().unwrap_or_else(|| panic!("{} needs a value", args[i])) };
    while i < args.len() {
        let v = value(i);
        match args[i].as_str() {
            "--data" => a.data.push(v),
            "--out" => a.out = v,
            "--hidden" => a.hidden = v.parse().unwrap(),
            "--superbatches" => a.superbatches = v.parse().unwrap(),
            "--superbatch-positions" => a.superbatch_positions = v.parse().unwrap(),
            "--batch" => a.batch = v.parse().unwrap(),
            "--lr" => a.lr = v.parse().unwrap(),
            "--lr-end" => a.lr_end = v.parse().unwrap(),
            "--wdl" => a.wdl = v.parse().unwrap(),
            "--wdl-end" => a.wdl_end = Some(v.parse().unwrap()),
            "--bucket-decay" => a.bucket_decay = v.parse().unwrap(),
            "--threads" => a.threads = v.parse().unwrap(),
            "--save-rate" => a.save_rate = v.parse().unwrap(),
            "--resume" => a.resume = Some(v),
            "--king-buckets" => a.king_buckets = v.parse().unwrap(),
            "--init-from" => a.init_from = Some(v),
            "--arch" => {
                a.pairwise = match v.as_str() {
                    "plain" => false,
                    "pairwise" => true,
                    _ => panic!("--arch must be plain or pairwise"),
                }
            }
            other => panic!("unknown option {other} (see the comment at the top of src/bin/train.rs)"),
        }
        i += 2;
    }
    assert!(!a.data.is_empty() && !a.out.is_empty(), "--data and --out are required");
    assert!(a.king_buckets == 4 || a.king_buckets == 8, "--king-buckets must be 4 or 8");
    assert!(a.resume.is_none() || a.init_from.is_none(), "--resume and --init-from do not go together");
    assert!(a.hidden % 2 == 0, "--hidden must be even");
    a
}

fn main() {
    let a = parse();
    let hidden = a.hidden;
    let king_buckets = a.king_buckets;
    let layout = if king_buckets == 8 { KING_LAYOUT_8 } else { KING_LAYOUT_4 };
    let rows = 768 * king_buckets;
    let pairwise = a.pairwise;
    let head: &[&str] = if pairwise { &["p1w", "p1b", "p2w", "p2b", "p3w", "p3b"] } else { &["l1w", "l1b"] };
    let mut format = vec![SavedFormat::id("l0w"), SavedFormat::id("l0f"), SavedFormat::id("l0b")];
    format.extend(head.iter().map(|&id| SavedFormat::id(id)));

    let mut trainer = ValueTrainerBuilder::default()
        .dual_perspective()
        .optimiser(AdamW)
        .inputs(ChessBucketsMirrored::new(layout))
        .output_buckets(MaterialCount::<OUTPUT_BUCKETS>)
        // Float weights, unfolded and untransposed: bullet_to_e2nn.py folds,
        // quantises and writes the engine's file (and can rescale it).
        .save_format(&format)
        .loss_fn(|output, target| output.sigmoid().power_error(target, LOSS_POWER))
        .build(|builder, stm_inputs, ntm_inputs, output_buckets| {
            // As train.py: the shared rows start like a 768-input layer
            // (uniform +-1/sqrt(768), here a normal of the same variance), the
            // buckets' own rows at 0, so the net starts as a plain one.
            let s768 = (1.0 / 768f32).sqrt() / 3f32.sqrt();
            let l0f = builder.new_weights("l0f", Shape::new(hidden, 768), InitSettings::Normal { mean: 0.0, stdev: s768 });
            let l0w = builder.new_weights("l0w", Shape::new(hidden, rows), InitSettings::Zeroed);
            let l0b = builder.new_weights("l0b", Shape::new(hidden, 1), InitSettings::Normal { mean: 0.0, stdev: s768 });
            let ft = |input| (l0w + l0f.repeat(king_buckets)).matmul(input) + l0b;

            if pairwise {
                // Each half of the units from its own rows of the weights
                // (bullet's multi-layer example; cheaper than slicing the units).
                let half = |input, start: usize, end: usize| {
                    ((l0w + l0f.repeat(king_buckets)).slice_rows(start, end).matmul(input) + l0b.slice_rows(start, end))
                        .crelu()
                };
                let h = hidden / 2;
                let stm = half(stm_inputs, 0, h) * half(stm_inputs, h, hidden);
                let ntm = half(ntm_inputs, 0, h) * half(ntm_inputs, h, hidden);
                let layer = |id: &str, inputs: usize, outputs: usize| {
                    let s = (1.0 / inputs as f32).sqrt() / 3f32.sqrt();
                    let init = || InitSettings::Normal { mean: 0.0, stdev: s };
                    let w = builder.new_weights(&format!("{id}w"), Shape::new(OUTPUT_BUCKETS * outputs, inputs), init());
                    let b = builder.new_weights(&format!("{id}b"), Shape::new(OUTPUT_BUCKETS * outputs, 1), init());
                    (w, b)
                };
                let (p1w, p1b) = layer("p1", hidden, L1);
                let (p2w, p2b) = layer("p2", L1, L2);
                let (p3w, p3b) = layer("p3", L2, 1);
                let h1 = (p1w.matmul(stm.concat(ntm)) + p1b).select(output_buckets).crelu();
                let h2 = (p2w.matmul(h1) + p2b).select(output_buckets).crelu();
                return (p3w.matmul(h2) + p3b).select(output_buckets);
            }

            // Output layers: torch.nn.Linear(2 x hidden, 8)'s scale.
            let s_out = (1.0 / (2 * hidden) as f32).sqrt() / 3f32.sqrt();
            let l1w = builder.new_weights("l1w", Shape::new(OUTPUT_BUCKETS, 2 * hidden), InitSettings::Normal { mean: 0.0, stdev: s_out });
            let l1b = builder.new_weights("l1b", Shape::new(OUTPUT_BUCKETS, 1), InitSettings::Normal { mean: 0.0, stdev: s_out });

            let stm = ft(stm_inputs).screlu();
            let ntm = ft(ntm_inputs).screlu();
            (l1w.matmul(stm.concat(ntm)) + l1b).select(output_buckets)
        });

    // Adam without weight decay, except the buckets' own first-layer weights:
    // decoupled decay `w *= 1 - lr x L` is train.py's --bucket-decay L.
    let plain = AdamWParams { decay: 0.0, ..Default::default() };
    trainer.optimiser.set_params(plain);
    trainer.optimiser.set_params_for_weight(
        "l0w",
        AdamWParams { decay: a.bucket_decay, min_weight: -OWN_CLIP, max_weight: OWN_CLIP, ..plain },
    );
    trainer.optimiser.set_params_for_weight(
        "l0f",
        AdamWParams { min_weight: -SHARED_CLIP, max_weight: SHARED_CLIP, ..plain },
    );
    if pairwise {
        trainer.optimiser.set_params_for_weight("p1w", AdamWParams { min_weight: -L1_CLIP, max_weight: L1_CLIP, ..plain });
    }

    let mut start = 1;
    if let Some(file) = &a.init_from {
        // Only the weights named in the file are replaced (all five from
        // e2nn_to_bullet.py, the first layer's three with --ft-only); a name
        // the network does not have or a size mismatch (hidden units, king
        // buckets) stops here.
        trainer.optimiser.load_weights_from_file(file).expect("--init-from: could not load the weights");
        println!("Warm start from {file}");
    }
    if let Some(dir) = &a.resume {
        trainer.load_from_checkpoint(dir);
        start = dir.rsplit('-').next().and_then(|n| n.parse::<usize>().ok()).expect("--resume <out>/e2-<N>") + 1;
    }

    let schedule = TrainingSchedule {
        net_id: "e2".to_string(),
        eval_scale: 400.0,
        steps: TrainingSteps {
            batch_size: a.batch,
            batches_per_superbatch: a.superbatch_positions / a.batch,
            start_superbatch: start,
            end_superbatch: a.superbatches,
        },
        wdl_scheduler: wdl::LinearWDL { start: a.wdl, end: a.wdl_end.unwrap_or(a.wdl) },
        lr_scheduler: lr::CosineDecayLR { initial_lr: a.lr, final_lr: a.lr * a.lr_end, final_superbatch: a.superbatches },
        save_rate: a.save_rate,
    };
    let settings = LocalSettings { threads: a.threads, test_set: None, output_directory: &a.out, batch_queue_size: 64 };
    let paths: Vec<&str> = a.data.iter().map(String::as_str).collect();
    let dataloader = DirectSequentialDataLoader::new(&paths);
    trainer.run(&schedule, &settings, &dataloader);
}
