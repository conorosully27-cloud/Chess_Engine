//! Converts Engine 2's datagen records (`engine2 datagen`, 32 bytes each)
//! into bullet's `ChessBoard` records (32 bytes each), for bullet's
//! `DirectSequentialDataLoader`.
//!
//!     convert <train-out.bin> <val-out.bin> <input.bin>...
//!
//! The last 1% of every input file goes to the validation file, as in
//! train.py, so training and validation positions come from different games.
//! Bullet reads its data in order: shuffle the training file afterwards with
//! `bullet-utils shuffle` (see README.md).
//!
//! Engine 2's record (scripts/nnue/data.py RECORD): u64 occupancy (a1 = bit 0),
//! u8 pieces[16] (one 4-bit piece per occupied square in square order, low
//! nibble first; 0-5 White P N B R Q K, 6-11 Black), i16 score and u8 result
//! (0 Black wins, 1 draw, 2 White wins) from White's side, u8 side to move
//! (0 White), 4 spare bytes.
//!
//! Bullet's record (bulletformat::ChessBoard): the same layout but from the
//! side to move's point of view: for Black to move the board is flipped
//! (square ^ 56) and the colours swapped; pieces are type (0-5) | 8 for the
//! side not to move; score and result are the side to move's; then u8 ksq
//! (own king, own view) and u8 opp_ksq (opponent's king, the opponent's view).
use std::fs::File;
use std::io::{BufReader, BufWriter, Read, Write};

const RECORD: usize = 32;
const VAL_FRACTION: f64 = 0.01;

fn convert(rec: &[u8; RECORD]) -> [u8; RECORD] {
    let occ = u64::from_le_bytes(rec[0..8].try_into().unwrap());
    let score = i16::from_le_bytes([rec[24], rec[25]]);
    let result = rec[26];
    let black = rec[27] == 1;

    // (square, bullet piece code), in the side to move's view
    let mut pieces = [(0u8, 0u8); 32];
    let mut n = 0;
    let (mut ksq, mut opp_ksq) = (0u8, 0u8);
    let mut bits = occ;
    while bits != 0 {
        let sq = bits.trailing_zeros() as u8;
        bits &= bits - 1;
        let pc = (rec[8 + n / 2] >> (4 * (n & 1))) & 15;
        let (white_piece, kind) = if pc < 6 { (true, pc) } else { (false, pc - 6) };
        let ours = white_piece != black;
        let view_sq = if black { sq ^ 56 } else { sq };
        if kind == 5 {
            if ours { ksq = view_sq } else { opp_ksq = view_sq ^ 56 }
        }
        pieces[n] = (view_sq, kind | if ours { 0 } else { 8 });
        n += 1;
    }
    // Bullet lists the pieces in the order of its (possibly flipped) squares.
    pieces[..n].sort_unstable_by_key(|p| p.0);

    let mut out = [0u8; RECORD];
    let mut new_occ = 0u64;
    for (i, &(sq, code)) in pieces[..n].iter().enumerate() {
        new_occ |= 1u64 << sq;
        out[8 + i / 2] |= code << (4 * (i & 1));
    }
    out[0..8].copy_from_slice(&new_occ.to_le_bytes());
    let (score, result) = if black { (score.saturating_neg(), 2 - result) } else { (score, result) };
    out[24..26].copy_from_slice(&score.to_le_bytes());
    out[26] = result;
    out[27] = ksq;
    out[28] = opp_ksq;
    out
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    if args.len() < 4 {
        eprintln!("usage: convert <train-out.bin> <val-out.bin> <input.bin>...");
        std::process::exit(1);
    }
    let mut train = BufWriter::with_capacity(1 << 24, File::create(&args[1]).expect("cannot create the training file"));
    let mut val = BufWriter::with_capacity(1 << 20, File::create(&args[2]).expect("cannot create the validation file"));
    let (mut n_train, mut n_val) = (0u64, 0u64);
    for path in &args[3..] {
        let len = std::fs::metadata(path).expect("cannot read an input file").len() as usize / RECORD;
        let split = len - (len as f64 * VAL_FRACTION) as usize;
        let mut reader = BufReader::with_capacity(1 << 24, File::open(path).unwrap());
        let mut rec = [0u8; RECORD];
        for i in 0..len {
            reader.read_exact(&mut rec).unwrap();
            let out = convert(&rec);
            if i < split {
                train.write_all(&out).unwrap();
                n_train += 1;
            } else {
                val.write_all(&out).unwrap();
                n_val += 1;
            }
        }
        eprintln!("{path}: {len} positions");
    }
    train.flush().unwrap();
    val.flush().unwrap();
    eprintln!("{n_train} training and {n_val} validation positions");
}
