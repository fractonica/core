# Proposal: Fracton arithmetic

**Status: draft for the owner's review, 2026-11-18. Not normative.** Nothing in `SPEC.md`, `include/fractonica.h`,
`src/` or any client was changed to write this. It answers four questions (what the factor sequence means today,
whether the Φ formula holds, what the idea claims rigorously, whether `5,13,5,5,7,11,9,4` is a special case) and then
proposes how the sound part enters the spec. Every number below was computed in exact integers by the script in the
appendix; one result was also read off the C core itself (§4.3).

## 0. Verdicts

| Question | Answer |
|---|---|
| Is Φ(n) = ⌈2ⁿ/5⌉·5 / 2ⁿ right, with a ceiling? | Yes. All 17 hand-checked values hold, and 130/128 and 65540/65536 are Φ(7) and Φ(16). |
| Is Φ ever 1? | Never, at any n (checked to n = 4096; one-line proof in §2.2). |
| Is Φ monotone? | Weakly decreasing: it never rises, but it stands still on half of all steps. (The brief that started this said "not monotone"; that is wrong.) |
| "Depth zero = 5/4" | Not with the formula as written: Φ(0) = 5, Φ(1) = 5/2, and 5/4 is Φ(2) = Φ(3) = Φ(4). Needs a choice of indexing (§2.3, question 1). |
| `0 ≡ 1 ≡ 5/4` | False as one equality: in any ring 0 = 1 makes every number 0. True as two separate relations that must not be chained (§3.1). |
| "Irrationals stop being irrational" | No. Rescaling the unit changes no number's rationality. What is true: the system holds only integer counts at a stated fineness, so √2 is never a value in it, only a count with a bounded error (§3.2). |
| Is the sequence a special case? | Of a two-parameter definition, yes, as one more instance beside the 2-and-5 one. Derived from the 5/4 rule, no: I could not derive it and I do not think it can be (§4). |
| Does anything in the clock already behave like Φ? | Yes, exactly: a Beta read on the Alpha's two-stroke odometer occupies 4 of 16, 52 of 256, 820 of 4,096 and 13,108 of 65,536 states, which is Φ(4), Φ(8), Φ(12), Φ(16) (§4.3). |

## 1. What the sequence means today

- **Where it is normative.** `SPEC.md` §3.1: `S = [5, 13, 5, 5, 7, 11, 9, 4]`, repeating; `P(0) = 1`,
  `P(L) = P(L−1) · S[(L−1) mod 8]`. A level-L cycle is `4 / P(L)` Saros and holds `S[L mod 8]` cycles of level L+1.
  §16.4 lists `P(0)` to `P(63)` as exact integers. Everything else (cycle index, glyph states, odometer, sync, units,
  ladder) is arithmetic on `P(L)`.
- **In code.** `src/frc_hierarchy.c`: the table `FACTORS`, the 64-bit table `PREFIXES` for levels 0–22, and base-10⁹
  limbs for 0–63. `FRC_SEQUENCE_LENGTH` is 8 in the header. The reference `fractonica.js` has the same constant
  (`DEFAULT_SEQUENCE`) and is the only implementation that accepts another sequence (`F.create({sequence})`,
  `F.createScale({sequence})`); the C core, and through it the web binding and the iOS kit, has it fixed.
- **What it is, structurally.** A mixed-radix place system over a frame of 4 Saros (one Alpha). The named units pair
  the factors: Nuclide = 7·11 = 77 Helions, Helion = 9·4 = 36 Preons, Preon = 5·13 = 65 Flavons, Flavon = 5·5 = 25
  Blinks. One turn of the word multiplies by `P(8) = 4,504,500 = 2²·3²·5³·7·11·13`.
- **What the spec does not say.** Why these eight numbers, in this order. No document in `core`, the top-level
  `SPEC.md`, `design/` or `reference/` records a rule that produces them (question 6).
- **The blink and the exactness rules.** One Blink is the level-12 cycle; spans and rates are whole-number ratios of
  prefixes (`frc_level_per_blink`, `frc_format_per_blink` take unsigned 64-bit numerator and denominator). `AGENTS.md`
  and `DESIGN.md` §5 already fix the style this proposal leans on: integer arithmetic only, one named rounding from
  the exact value, and a boundary is returned as *the first tick at or after it* (a ceiling).

## 2. The formula, verified

In this document n is called the **fold** (the number of halvings), not the depth, because `SPEC.md` §1 already
defines depth as level + 1 and pitfall 6 exists because those two get confused (question 8).

### 2.1 Table, folds 0 to 20

`Φ(n) = 5 · ⌈2ⁿ / 5⌉ / 2ⁿ`. "Count" is ⌈2ⁿ/5⌉. The unreduced fraction is the one to keep (§2.4).

| n | count | Φ(n) unreduced | lowest terms | 2ⁿ mod 5 | excess over 1 | decimal |
|---|---|---|---|---|---|---|
| 0 | 1 | 5/1 | 5 | 1 | 4/1 | 5 |
| 1 | 1 | 5/2 | 5/2 | 2 | 3/2 | 2.5 |
| 2 | 1 | 5/4 | 5/4 | 4 | 1/4 | 1.25 |
| 3 | 2 | 10/8 | 5/4 | 3 | 2/8 | 1.25 |
| 4 | 4 | 20/16 | 5/4 | 1 | 4/16 | 1.25 |
| 5 | 7 | 35/32 | 35/32 | 2 | 3/32 | 1.09375 |
| 6 | 13 | 65/64 | 65/64 | 4 | 1/64 | 1.015625 |
| 7 | 26 | 130/128 | 65/64 | 3 | 2/128 | 1.015625 |
| 8 | 52 | 260/256 | 65/64 | 1 | 4/256 | 1.015625 |
| 9 | 103 | 515/512 | 515/512 | 2 | 3/512 | 1.005859375 |
| 10 | 205 | 1025/1024 | 1025/1024 | 4 | 1/1024 | 1.0009765625 |
| 11 | 410 | 2050/2048 | 1025/1024 | 3 | 2/2048 | 1.0009765625 |
| 12 | 820 | 4100/4096 | 1025/1024 | 1 | 4/4096 | 1.0009765625 |
| 13 | 1,639 | 8195/8192 | 8195/8192 | 2 | 3/8192 | 1.000366210937… |
| 14 | 3,277 | 16385/16384 | 16385/16384 | 4 | 1/16384 | 1.000061035156… |
| 15 | 6,554 | 32770/32768 | 16385/16384 | 3 | 2/32768 | 1.000061035156… |
| 16 | 13,108 | 65540/65536 | 16385/16384 | 1 | 4/65536 | 1.000061035156… |
| 17 | 26,215 | 131075/131072 | 131075/131072 | 2 | 3/131072 | 1.000022888183… |
| 18 | 52,429 | 262145/262144 | 262145/262144 | 4 | 1/262144 | 1.000003814697… |
| 19 | 104,858 | 524290/524288 | 262145/262144 | 3 | 2/524288 | 1.000003814697… |
| 20 | 209,716 | 1048580/1048576 | 262145/262144 | 1 | 4/1048576 | 1.000003814697… |

The brackets must be a ceiling. With a floor the values are 0, 0, 0, 5/8, 15/16, … and approach 1 from below; with
rounding to nearest they fall on both sides. Only the ceiling gives 130/128 and 65540/65536.

### 2.2 What is provable about it

1. **Never 1.** Φ(n) = 1 would need 5 to divide 2ⁿ. It never does. This one fact, gcd(2, 5) = 1, is the whole engine.
2. **The excess.** Φ(n) − 1 = (5 − 2ⁿ mod 5) / 2ⁿ. The residues 2ⁿ mod 5 run 1, 2, 4, 3 and repeat with period 4
   (2 is a primitive root of 5), so the excess numerators run **4, 3, 1, 2**.
3. **Weakly decreasing.** From one fold to the next the excess is multiplied by 3/8, 1/6, 1, 1 (for n ≡ 0, 1, 2, 3
   mod 4). It never grows. It is unchanged on exactly half of all steps, and it shrinks by 16 over each period of 4.
4. **Plateaus.** Φ(4k+2) = Φ(4k+3) = Φ(4k+4) = (N+1)/N with N = 4^(2k+1): 5/4, 65/64, 1025/1024, 16385/16384, …
   (4^odd + 1 is divisible by 5). Between plateaus sits one value, Φ(4k+1) = 1 + 3/2^(4k+1): 5/2, 35/32, 515/512, …
5. **The absolute mismatch never shrinks.** Counted in quanta of 1/2ⁿ it is always 1, 2, 3 or 4. Only the *relative*
   mismatch goes to zero, like 2⁻ⁿ. This is the precise content of "huge at the coarse end, invisible at the fine end".

### 2.3 Indexing: where is "depth zero"?

The formula as written and the sentence "depth zero is 25 %" disagree by two folds. The two repairs:

- **A (recommended): keep n exactly as written.** Fold 0 is the whole frame, 5. Fold 1 is half of it, 5/2. Fold 2 is
  the quarter, **5/4, the Fracton**: the finest single quantum that still covers 1, because ⌈2ⁿ/5⌉ = 1 only for
  n = 0, 1, 2. Your examples keep their numbers (fold 7 → 130/128, fold 16 → 65540/65536), and the folds have a
  meaning in the clock (§4.3: fold 0 is the Alpha, fold 2 the Saros, fold 4k is k two-stroke glyphs).
- **B: shift, so the Fracton is index 0.** Φ′(d) = ⌈2ᵈ / u⌉ · u / 2ᵈ with u = 5/4. Then Φ′(0) = 5/4 as you wrote,
  but 130/128 becomes depth 5 and 65540/65536 depth 14.

Both describe the same numbers. I recommend A; it is your formula unchanged, and only the phrase "depth zero" moves.

### 2.4 What the plateaus mean for "depth"

Φ's *value* does not tell you the fold: 65/64 is the answer at folds 6, 7 and 8. So the fold cannot be defined by
the ratio; it has to be carried. Your own notation already does this: 130/128 is not "65/64 unreduced", it is the
pair (26 quanta, fold 7). The rule this suggests, and that §5 adopts: **a quantity is a pair (count, fold) and is
never reduced**, the way 1.50 is not 1.5 in measurement. Folds 6, 7, 8 are three different grids on which 1 happens
to read the same; a different quantity (√2, 1/3) reads differently on each.

The natural stride of the 2-and-5 pair is 4 folds (the period of 2ⁿ mod 5), a factor of 16. In strides the readings
of 1 are strictly decreasing: 20/16, 260/256, 4100/4096, 65540/65536, i.e. (16ᵏ + 4) / 16ᵏ.

## 3. What is claimed, rigorously

### 3.1 `0 ≡ 1 ≡ 5/4`

As a single equality it cannot stand. If 0 = 1 in a system with addition and multiplication, then for every x,
x = x·1 = x·0 = 0: there is one number. Three sound relations hide in the sentence, and they are different relations:

- **Cycle closure, 0 ≡ whole.** The end of a cycle is the start of the next. This is arithmetic on a circle
  (phase modulo one cycle), is purely additive, and is what the clock already does at every level.
- **Reading, 1 ≈ₙ Φ(n).** At fold n the unit *reads as* Φ(n): the first grid point at or after 1. At fold 2 the unit
  reads as 5/4, and so does every x with 0 < x ≤ 5/4. This is an equivalence at a stated fold ("same count"), not an
  equality of numbers, and 0 is not in that class (0 reads as 0).
- **No identity element.** See §3.3: the grid numbers form a system closed under + and × that has no 1 in it. This
  is the exact form of "identity is not a singleton".

Chaining the first two to get 0 ≡ 1 ≡ 5/4 uses transitivity across two different relations, which is not valid.
(The three numbers are all equal modulo 1/4, but that also identifies every quarter point, so it cannot be what you
mean.)

### 3.2 Irrational numbers

- **Not claimed, because false:** that √2 or π becomes rational. Rationality does not depend on the unit; x is
  rational exactly when x/(5/4) is.
- **Claimed, and true:** the system contains only integer counts at a stated fold. Every element is of the form
  5k/2ⁿ. √2 is not an element at any fold; it is a *rule that yields a count at each fold*, the least k with
  (5k/2ⁿ)² ≥ 2, computable in integers alone (k = 1, 2, 5, 37, 73, 1159, 18537, 296583 at folds 0, 2, 4, 7, 8, 12,
  16, 20). The same holds for 1/3 and for 1: none of them is on the grid; each has a count and an error below one
  quantum. In this system 1, 1/3 and √2 have the same status. That equal treatment is the real content of the idea.
- **Zooming out is exact.** The count at fold n is ⌈count at fold n+1 / 2⌉, for every real number (checked for
  rationals and √2 over 200 folds). A coarse reading never needs the fine value recomputed, and readings at different
  folds can never contradict each other.
- **The honest limit.** If you let n run to infinity and keep the whole sequence of counts, you have rebuilt the real
  numbers. The framework avoids irrationals by *never completing* the limit: a quantity always states its fold. That
  is a finitist discipline (the one the core already follows), not a new kind of number.

### 3.3 "A unit is a relationship, not a singleton"

Two statements, one sound and one not:

- **Sound.** Let G be all grid numbers 5k/2ⁿ. G is closed under addition, subtraction and multiplication
  (5k/2ⁿ · 5k′/2ᵐ = 5·(5kk′)/2ⁿ⁺ᵐ), and 1 is not in G. Algebraically G is the ideal generated by 5 in the dyadic
  rationals: a ring without an identity. Its nearest thing to an identity is the sequence Φ(n): Φ(n)·x differs from x
  by less than one quantum of fold n for every x below 5/4 (in general below 5 / (5 − 2ⁿ mod 5)). So Φ(n) is an
  approximate identity that gets better with n and is never exact. And what the dyadic rationals have that G lacks is
  a five-element remainder (ℤ[½]/5 ≅ ℤ/5): the residues 1, 2, 4, 3 of §2.2 are the unit walking round it.
- **Not sound as stated.** "There is no singleton." The count 1 (one quantum) is an ordinary 1, and counting needs
  it. The idea does not remove the singleton; it moves it: the indivisible thing is the quantum of the current fold,
  and what is denied is that the *named unit* is a whole number of quanta at any fold.

### 3.4 Division by N

"We divide by N five-quarters, not by N ones" has two readings, and they are different operations:

- **Equal parts.** Cut a quantity into N equal parts. On the grid this is exact only when N divides the count (after
  refining by twos); otherwise the result is read at a stated fold with an error below that fold's quantum. In
  particular 5 ÷ 5, the frame cut into its five ones, is never exact, and its reading at fold n **is Φ(n)**. This is
  the rigorous version of "the unit is defined as a ratio": the unit is the quotient 5 ÷ 5 as the dyadic grid sees it.
- **Unit conversion.** x ÷ (N Fractons) = x / (5N/4) = 4x / 5N. This is ordinary division after converting N from
  Fractons to ones. As an operation on bare numbers it is not a division (x ÷ 1 would not be x). It becomes sound
  the moment every count carries its unit, which is how the clock already writes them (`5η 12ι`, `34.2 pB`): a bare
  number then exists only as the ratio of two quantities of the same kind. In that reading the frame is 4 Fractons,
  5 ÷ (5/4) = 4, which is the Alpha's 4 Saros (§4.3).

Declaring 5/4 the multiplicative identity and redefining multiplication to match (a ⊗ b = a·b·4/5) is consistent
but empty: it is the ordinary numbers relabelled, and nothing computed changes.

### 3.5 The physics

"A bridge between the non-Euclidean space of the quantum world and smooth Euclidean geometry" is an **analogy**, and
the document should say so if it says it at all. What the arithmetic supports: on the grid, Pythagoras fails by a
bounded, shrinking amount (the unit square's diagonal squared exceeds 2 by 0.44 at fold 4, 0.033 at fold 8, 0.00013
at fold 16), and the absolute mismatch of the unit stays 1–4 quanta at every scale while the relative one vanishes.
That is how any discretisation approaches a continuum. It is a rounding defect, not curvature, and nothing here is
quantum mechanics. The spec already takes this tone where it meets physics (§16.2: "a description, not a rule of the
clock").

## 4. Is `5, 13, 5, 5, 7, 11, 9, 4` a special case?

### 4.1 The generalisation that does contain both

Take a **frame** of W natural units and a **word** S of whole-number factors with prefix products P(L). The level-L
grid is the multiples of W / P(L), and the unit reads as

```
Φ(W, S; L) = ⌈P(L) / W⌉ · W / P(L)        the first level-L grid point at or after 1
```

- Your formula is **W = 5, S = [2]** (a frame of five, halved again and again).
- The clock is **W = 4, S = [5, 13, 5, 5, 7, 11, 9, 4]** (a frame of four Saros, divided by the word): the Saros read
  on the level-L cycle grid.

| Level | P(L) | Cycles that cover one Saros | Φ(4, S; L) | Exact Saros ÷ cycle |
|---|---|---|---|---|
| 0 α | 1 | 1 | 4 | 1/4 |
| 1 β | 5 | 2 | 8/5 = 1.6 | **5/4** |
| 2 γ | 65 | 17 | 68/65 = 1.0462 | 65/4 |
| 3 δ | 325 | 82 | 328/325 = 1.0092 | 325/4 |
| 4 ε | 1,625 | 407 | 1628/1625 = 1.0018 | 1625/4 |
| 5 ζ | 11,375 | 2,844 | 11376/11375 = 1.000088 | 11375/4 |
| 6 η | 125,125 | 31,282 | 125128/125125 = 1.000024 | 125125/4 |
| 7 θ | 1,126,125 | 281,532 | 1126128/1126125 = 1.0000027 | 1126125/4 |
| 8 ι | 4,504,500 | 1,126,125 | **1 exactly** | 1126125 |
| 9+ | | | 1 exactly | whole |

So the clock is an instance of the same definition, **with one difference that matters**: your pair never closes
(5 never divides 2ⁿ), but the clock's does. The word ends in 4 and the frame is 4, so from the Preon down a Saros is
a whole number of cycles (1,126,125 Preons) and Φ is exactly 1. If "never one" is the principle, the present sequence
honours it for levels 0–7 and breaks it at level 8 (question 3).

### 4.2 What I could not derive, and why

The sequence does **not** fall out of the 5/4 rule, and I do not think any honest argument makes it.

- A pure 2-and-5 scale only ever produces 2s and 5s. The word needs 3, 7, 11 and 13.
- A product identity cannot fix the order: 6,720 different orderings of the same eight numbers have the same P(8).
  The order is what makes Nuclide = 77 Helions and Helion = 36 Preons, and it is not determined by any ratio.
- At least part of the word is **empirical**. The solar sync needs 19 Helions ≈ 4 days, which pins the product of the
  first six factors: P(6)/19 = 6585.5263 days is the Saros length that would give zero drift (the figure in §7.4),
  against a real mean of 6585.3211. 125,125 was fitted to the sky, to 31 parts per million. A rule about 2 and 5
  cannot know the length of the Saros in days.
- With a free choice of base and exponent, "bⁿ + 1 contains the prime p" can be arranged for any small prime
  (5 = 2²+1, 13 | 2⁶+1, 11 | 2⁵+1, 7·11·13 = 10³+1, 9 = 2³+1). A recipe that can produce anything explains nothing,
  so I do not offer one.

What is missing for a derivation: a rule, fixed in advance, that selects the primes 3, 7, 11, 13, their exponents
(2², 3², 5³) and the order. If you have the reasoning that originally produced the word, I can test whether the
generalisation contains it (question 6).

### 4.3 Real links (observations, each checked; none is a derivation)

1. **The Alpha is the Fracton picture.** One Alpha is 4 Saros and 5 Betas, so one Saros is exactly 5/4 Beta. Take the
   Beta as "one": the Alpha is the frame 5 (fold 0), the half-Alpha 5/2 (fold 1, the Alpha's node) and the Saros 5/4
   (fold 2). The eclipse period, the one whole that nature supplies, is the Fracton, and the clock's position
   coordinate already counts in it.
2. **The Alpha's odometer is Φ, in the shipped core.** Two-stroke glyphs have 16 states, so k of them cut the Alpha
   into 16ᵏ: folds 4, 8, 12, 16. Reading `frc_odometer_at` at level 0 around the first Beta boundary of Alphas 6 and
   7 gives states 3, 51, 819, 13,107 complete, so a Beta occupies **4 of 16, 52 of 256, 820 of 4,096, 13,108 of
   65,536** states: Φ(4) = 20/16, Φ(8) = 260/256, Φ(12) = 4100/4096, Φ(16) = 65540/65536. Your "depth 16" figure is
   one Beta on four glyphs.
3. **Every level is cut two ways.** A cycle has 4 quarters (peak, node, valley, end; the glyph's 4M states) and
   `S[L]` children. The ratio children : quarters down the word is 5/4, 13/4, 5/4, 5/4, 7/4, 11/4, 9/4, 1. Three of
   the eight are the Fracton; the last is 1, where Preons are exactly the quarters of θ.
4. **65.** The first two factors give P(2) = 5·13 = 65 = 2⁶ + 1, the numerator of Φ(6) = 65/64.
5. **One turn of the word.** P(8) = 4 · 10⁶ · (9/8) · (1001/1000), and 9/8 and 1001/1000 are both of the Φ form
   (9 = 3·⌈8/3⌉; 1001 = 7·⌈1000/7⌉ = 11·⌈1000/11⌉ = 13·⌈1000/13⌉). True, but any number with these prime factors
   can be written this way.
6. **5/4 as a sum.** 1 + 1/5 + 1/25 + … = 5/4: a whole plus all its nested fifths. The reference library's
   cumulative macro scale is this sum followed by doubling; with the word `[5]` it returns 5/4, 5/2, 5 of the base
   period. With the real word the same sum is 1.219174…, not 5/4. This branch exists in `fractonica.js` only, not in
   `SPEC.md` or the C core.

What the extra primes buy, by your own criterion: on a grid, the fractions that terminate are those whose
denominator divides some P(L). A 2-and-5 scale terminates the same fractions as decimals do, so a third never ends.
The word terminates every fraction of an Alpha with a denominator built from 2, 3, 5, 7, 11, 13 (a thirteenth is
whole from level 2, a seventh from level 5, an eleventh from level 6, a third from level 7). For "an arithmetic
without non-terminating fractions" the existing word is the stronger design, and replacing it with a 2-and-5 scale
would be a step back.

## 5. Proposal

**In one line:** keep the sequence and every reading exactly as they are; add the number model the clock already
obeys as an explicit section; add Φ in its general form with the two instances; optionally expose it in the API.
Do not write the claims of §3 that fail into the spec.

### 5.1 Definitions (proposed `SPEC.md` §17, "Number model and the Fracton")

- **Frame and word.** A frame of W units and a word S with prefixes P(L), as §3.1 already has for W = 4. The
  **Fracton pair** is the frame 5 with the word `[2]`.
- **Quantum, grid.** q(L) = W / P(L); the grid of level L is its whole multiples. Each grid contains the one above.
- **Quantity.** A pair (count, level), value count · q(level). Never reduced: the level is part of the datum.
- **Reading.** The reading of an exact value x at level L is the count ⌈x / q(L)⌉, "the first grid point at or after
  x". This is the boundary rule of `DESIGN.md` §5 stated once for all grids. The count of *completed* quanta is the
  floor, which is what cycle and state indices are (§3.2, §4.1 of the spec); for a value off the grid the two differ
  by exactly one.
- **Φ.** Φ(W, S; L) is the reading of 1, as a value. **Fracton**: 5/4, the reading of 1 at fold 2 of the Fracton pair
  and the exact ratio Saros : Beta.

### 5.2 Arithmetic rules

For the Fracton pair, writing (k, n) for 5k/2ⁿ; the same rules hold on any frame and word with P(L) in place of 2ⁿ.

| Operation | Rule | Exact? |
|---|---|---|
| Refine | (k, n) = (2ᵐ·k, n+m) | always |
| Coarsen | (⌈k / 2ᵐ⌉, n−m) | only if 2ᵐ divides k; else excess < q(n−m) |
| Add, subtract | refine to the finer fold, then add counts | always |
| Multiply by a whole number N | (N·k, n) | always |
| Multiply two quantities | (5·k·k′, n+n′) | always |
| Divide into N equal parts, result at fold m ≥ n | (⌈k·2ᵐ⁻ⁿ / N⌉, m) | only if N divides k·2ᵐ⁻ⁿ; else excess < q(m) |
| Ratio of two quantities | the pair of whole numbers k·2ⁿ′ : k′·2ⁿ | always; a bare number, not a quantity |
| Read a rational p/q at fold n | ⌈p·2ⁿ / 5q⌉ | excess < q(n) |
| Read a root or a constant | the least count whose value is at or above it, from an integer rule | excess < q(n) |

- **Rounding:** one rounding per result, from the exact value, always the ceiling above. The result's fold is stated
  by the caller; nothing chooses a fold silently.
- **Representable set at fold n:** { 5k/2ⁿ }. Over all folds: the numbers 5k/2ⁿ, which exclude 1 and every other
  number that is not five times a dyadic rational.
- **Error bound:** for every real x, 0 ≤ reading − x < q(n) = 5/2ⁿ. For the unit itself the excess is exactly
  (5 − 2ⁿ mod 5)/2ⁿ. Sums of m readings can exceed the reading of the sum by at most m − 1 quanta.
- **Consistency:** the count at fold n is ⌈count at fold n+1 / 2⌉.

### 5.3 What changes and what stays

| | Change |
|---|---|
| `S`, `P(L)`, positions, cycles, glyphs, odometer, sync, Pentads, units, ladder, all vectors of §12, §15.6, §16.5 | **None.** |
| `SPEC.md` | 2.2.0 → 2.3.0, additive: new §17 with §5.1–5.2, the table of §2.1 and the table of §4.1 as test vectors. A sentence in §3.1 pointing to it. The top-level `SPEC.md` and `core/docs/SPEC.md` are identical today and must change together. |
| `DESIGN.md` | §5 gains one paragraph: the ceiling rule is the reading rule of §17. |
| C core (optional, question 5) | 0.2.0 → 0.3.0, additive: `src/frc_fracton.c`, `tests/test_fracton.c`, an oracle generator in `tools/oracle/`. No table, no RAM, no float, `uint64_t` only. |
| Bindings (only with the above) | New exports in the web `fractonica.js` / `.d.ts` and in FractonicaKit. Nothing existing changes. |
| Devices, hub, dashboard | Nothing. |

A sketch of the API, to show its size, not to fix names:

```c
/* value = frame * count / 2^fold, for the Fracton pair frame = 5 */
frc_status_t frc_fracton_unit(uint8_t fold, uint64_t *count, uint64_t *num, uint64_t *den); /* Φ: num/den unreduced */
frc_status_t frc_fracton_read(uint64_t p, uint64_t q, uint8_t fold, uint64_t *count);       /* ⌈p·2^fold / 5q⌉   */
frc_status_t frc_level_unit(uint8_t level, uint64_t *count, uint64_t *num, uint64_t *den);  /* Φ(4, S; level)     */
```

Bounds: 5·⌈2ⁿ/5⌉ ≤ 2ⁿ + 4, so Φ's numerator and denominator fit 64 bits for every fold up to 63; the clock instance
fits to level 22, the limit `frc_prefix` already has. `frc_format_per_blink`-style text needs no new formatter.

### 5.4 What I recommend against

- **Replacing or re-deriving the word.** It would change every prefix, vector and client, lose the solar sync, and
  terminate fewer fractions (§4.3).
- **Normative text saying** 0 ≡ 1 ≡ 5/4, that irrationals become rational, or that the grid is non-Euclidean or
  quantum. The first is false as written, the second is false, the third is an analogy. A short, labelled motivation
  note can carry the picture; §3 has wording that is true.
- **Reducing fractions** in any reading of Φ. 130/128 carries its fold; 65/64 has lost it.

## 6. Open questions

1. **Indexing.** A (the formula as written; the Fracton is fold 2; your 7 and 16 stand) or B (shifted so the Fracton
   is index 0; they become 5 and 14)? I recommend A.
2. **The two basic quantities.** Is §4.3 item 1 the meaning you intend: the Beta is "one", the Saros is the Fracton,
   the Alpha is the frame? If the 5/4 should live somewhere else, the definitions stand but the examples change.
3. **Never one.** Must the unit never be a whole number of quanta at *any* level? Today a Saros is a whole number of
   Preons and of everything finer. Keeping the word means accepting that the property belongs to the Fracton pair
   and to levels 0–7; enforcing it everywhere means removing the 4 from the word, which breaks everything.
4. **Division.** Equal parts, or unit conversion (§3.4)? The rules of §5.2 give equal parts and treat conversion as
   bookkeeping of units.
5. **Scope.** A spec section only, or the API of §5.3 too? The section alone costs no code.
6. **Where the word came from.** Is there a rule or a search that produced 5, 13, 5, 5, 7, 11, 9, 4? Nothing in the
   repositories records one.
7. **The physics paragraph.** Leave it out, or keep it as a labelled analogy?
8. **Names.** "Fold" for n, to keep "depth" as level + 1? And "Fracton" for 5/4 next to the fracton ordinals of
   §15.2 (Monofracton …), and "pentadic" next to the Pentads of §7.5: acceptable overlaps, or new words?
9. **Generality.** Fix the pair at (5, 2), or let the API take any frame and base?

## Appendix: verification

`node` with BigInt, no floating point. This reproduces the tables of §2.1 and §4.1 and asserts §2.2; the fuller
script used for this document also checked the consistency rule, the product rule, the √2 counts and the sums of
§4.3, and a C program linked against `src/*.c` produced the odometer figures of §4.3 item 2.

```js
const cdiv = (a, b) => (a + b - 1n) / b;                                  // ceiling, a >= 0, b > 0
const phi = (W, P) => { const k = cdiv(P, W); return [k, W * k, P]; };    // count, numerator, denominator
const want = [4n, 3n, 1n, 2n];
let last = null;
for (let n = 0; n <= 4096; n++) {
  const [k, num, den] = phi(5n, 2n ** BigInt(n));
  if (num === den) throw new Error('Φ = 1 at ' + n);
  if (num - den !== want[n % 4] || num - den !== 5n - den % 5n) throw new Error('excess at ' + n);
  if (last && num * last[1] > last[0] * den) throw new Error('Φ rose at ' + n);
  last = [num, den];
  if (n <= 20) console.log(n, String(k), `${num}/${den}`);
}
const S = [5n, 13n, 5n, 5n, 7n, 11n, 9n, 4n];
let P = 1n;
for (let L = 0; L <= 10; L++) {
  const [k, num, den] = phi(4n, P);
  console.log(`level ${L}: P = ${P}, ${k} cycles cover a Saros, Φ = ${num}/${den}`);
  P *= S[L % 8];
}
```
