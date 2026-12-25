/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
/* Build-time declarations for syllable predicates. Edit this file. */
RULE_CONST(A, 1);
RULE_CONST(AB, 2);
RULE_CONST(AC, 3);
RULE_CONST(E, 4);
RULE_CONST(EC, 5);
RULE_CONST(I, 6);
RULE_CONST(O, 7);
RULE_CONST(OC, 8);
RULE_CONST(OH, 9);
RULE_CONST(U, 10);
RULE_CONST(UH, 11);
RULE_CONST(Y, 12);
RULE_CONST(DD, 13);
RULE_CONST(GRAMMAR_COMPLETE, 0);
RULE_CONST(GRAMMAR_SHAPE_PROBE, 1);
RULE_CONST(GRAMMAR_LIVE_PREFIX, 2);

/* Pack short onset and coda spellings into integers. */
RULE_FUNCTION(BronzeCoreU32, two, (unsigned a, unsigned b));
RULE_RETURN(((BronzeCoreU32)a << 8) | b);
RULE_END();

RULE_FUNCTION(BronzeCoreU32, three, (unsigned a, unsigned b, unsigned c));
RULE_RETURN((two(a, b) << 8) | c);
RULE_END();

/* Vowel identity and onset spelling. */
RULE_FUNCTION(int, vowel, (unsigned c));
RULE_RETURN((c >= A) && (c <= Y));
RULE_END();

RULE_FUNCTION(int, onset_allowed, (BronzeCoreU32 o, unsigned first));
RULE_LOCAL(int, front, first == E || first == EC || first == I);
RULE_LOCAL(int, cfront, front || (first == Y));
RULE_IF(o == 'c');
RULE_RETURN(!cfront);
RULE_END();
RULE_IF(o == 'k');
RULE_RETURN(cfront);
RULE_END();
RULE_IF((o == 'g') || (o == two('n', 'g')));
RULE_RETURN(!front);
RULE_END();
RULE_IF((o == two('g', 'h')) || (o == three('n', 'g', 'h')));
RULE_RETURN(front);
RULE_END();
RULE_RETURN(o == 0 || o == DD || o == 'b' || o == 'd' || o == 'h' || o == 'l' ||
            o == 'm' || o == 'n' || o == 'p' || o == 'r' || o == 's' ||
            o == 't' || o == 'v' || o == 'x' || o == two('c', 'h') ||
            o == two('k', 'h') || o == two('n', 'h') || o == two('p', 'h') ||
            o == two('t', 'h') || o == two('t', 'r'));
RULE_END();

/* Coda classes, including checked syllables. */
RULE_FUNCTION(int, coda_allowed, (unsigned t));
RULE_RETURN(t == 0 || t == 'm' || t == 'n' || t == 'p' || t == 't' ||
            t == 'c' || t == two('c', 'h') || t == two('n', 'g') ||
            t == two('n', 'h'));
RULE_END();

RULE_FUNCTION(int, checked, (unsigned t));
RULE_RETURN(t == 'p' || t == 't' || t == 'c' || t == two('c', 'h'));
RULE_END();

/* Vowel nucleus and final glide rules. */
RULE_FUNCTION(int,
              nucleus,
              (BronzeCoreU32 o,
               unsigned a,
               unsigned b,
               int tailed,
               int medial,
               int probe));
RULE_IF(b == 0);
RULE_RETURN(vowel(a) && (tailed || probe || (!(a == AB || a == AC))));
RULE_END();
RULE_IF(b == A);
RULE_RETURN((!tailed) && (((!medial) && (a == I || a == U || a == UH)) ||
                          (medial && (a == Y))));
RULE_END();
RULE_IF((!tailed) && (!probe));
RULE_RETURN(0);
RULE_END();
RULE_IF(b == EC);
RULE_RETURN(((a == I) && (!medial) && (o != 0)) ||
            ((a == Y) && (medial || (o == 0))));
RULE_END();
RULE_RETURN((!medial) && (((a == U) && (b == OC)) || ((a == UH) && (b == OH))));
RULE_END();

RULE_FUNCTION(int,
              offglide,
              (int medial, unsigned a, unsigned b, unsigned off));
RULE_IF(b == 0);
RULE_IF(off == I);
RULE_RETURN(a == A || a == O || a == OC || a == OH || a == U || a == UH);
RULE_END();
RULE_IF(off == Y);
RULE_RETURN(a == A || a == AC);
RULE_END();
RULE_IF(off == O);
RULE_RETURN(a == A || a == E);
RULE_END();
RULE_RETURN((off == U) &&
            ((a == A || a == AC || a == EC || a == I || a == UH) ||
             (medial && (a == Y))));
RULE_END();
RULE_IF(off == I);
RULE_RETURN(((a == U) && (b == OC)) || ((a == UH) && (b == OH)));
RULE_END();
RULE_RETURN((off == U) &&
            (((a == I || a == Y) && (b == EC)) || ((a == UH) && (b == OH))));
RULE_END();

/* Combine vowel, glide and coda predicates. */
RULE_FUNCTION(int,
              body,
              (BronzeCoreU32 o,
               unsigned a,
               unsigned b,
               unsigned c,
               unsigned t,
               int medial,
               int probe));
RULE_IF(t != 0);
RULE_IF((c != 0) || (!nucleus(o, a, b, 1, medial, probe)));
RULE_RETURN(0);
RULE_END();
RULE_IF((t == two('c', 'h')) || (t == two('n', 'h')));
RULE_RETURN((b == 0) && (a == A || a == EC || a == I || a == Y));
RULE_END();
RULE_IF(b == 0);
RULE_IF((a == OH || a == I || a == Y) && (t == 'c' || t == two('n', 'g')));
RULE_RETURN(0);
RULE_END();
RULE_IF((a == UH) && (t == 'm' || t == 'p' || t == 'n'));
RULE_RETURN(0);
RULE_END();
RULE_END();
RULE_RETURN(1);
RULE_END();
RULE_IF(c != 0);
RULE_RETURN(nucleus(o, a, b, 1, medial, probe) && offglide(medial, a, b, c));
RULE_END();
RULE_IF(nucleus(o, a, b, 0, medial, probe));
RULE_RETURN(1);
RULE_END();
RULE_RETURN((b != 0) && nucleus(o, a, 0, 1, medial, probe) &&
            offglide(medial, a, 0, b));
RULE_END();

/* Constrain the medial glide. */
RULE_FUNCTION(int, medial_allowed, (BronzeCoreU32 o, unsigned w, unsigned a));
RULE_IF(w == O);
RULE_RETURN(a == A || a == AB || a == E);
RULE_END();
RULE_IF(w != U);
RULE_RETURN(0);
RULE_END();
RULE_RETURN((a == AC || a == EC || a == Y) ||
            ((a == OH) &&
             (o == 'h' || o == two('k', 'h') || o == two('t', 'h'))));
RULE_END();

/* Complete syllable and in-progress composition validation.
   probe 1 allows exploratory shapes; probe 2 accepts live prefixes
   that can still complete without replacing a letter. */
RULE_FUNCTION(int,
              grammar,
              (BronzeCoreU32 o,
               unsigned a,
               unsigned b,
               unsigned c,
               unsigned t,
               unsigned tone,
               int strict,
               int probe,
               int foreign_onset));
RULE_IF((!vowel(a)) || (!coda_allowed(t)));
RULE_RETURN(0);
RULE_END();
RULE_IF(strict&& checked(t) && (!(tone == 1 || tone == 5)));
RULE_RETURN(0);
RULE_END();
RULE_IF(o == 'q');
RULE_IF((a != U) || (b == 0));
RULE_RETURN(0);
RULE_END();
RULE_IF((b == UH) && (c == 0) && (t == 0));
RULE_RETURN(probe == GRAMMAR_SHAPE_PROBE);
RULE_END();
RULE_IF((b == OC) && (c == 0));
RULE_RETURN((t == 'c') || (probe && (t == 0)));
RULE_END();
RULE_RETURN((b == A || b == AB || b == AC || b == E || b == EC || b == I ||
             b == OH || b == Y) &&
            body(o, b, c, 0, t, 1, probe));
RULE_END();
RULE_IF((o == 'g') && (a == I));
RULE_IF((b == 0) || (b == EC));
RULE_RETURN(body(o, a, b, c, t, 0, probe));
RULE_END();
RULE_RETURN((b != I) &&
            (body(o, b, c, 0, t, 0, probe) ||
             (medial_allowed(o, b, c) && body(o, c, 0, 0, t, 1, probe))));
RULE_END();
RULE_IF(!onset_allowed(o, a) &&
        !(foreign_onset && (o == 'f' || o == 'j' || o == 'w' || o == 'z')));
RULE_RETURN(0);
RULE_END();
RULE_IF((a == O) && (b == O) && (c == 0));
RULE_RETURN((t == two('n', 'g')) || (probe && (t == 0)));
RULE_END();
RULE_IF((b != 0) && medial_allowed(o, a, b) && body(o, b, c, 0, t, 1, probe));
RULE_RETURN(1);
RULE_END();
RULE_RETURN(body(o, a, b, c, t, 0, probe));
RULE_END();
