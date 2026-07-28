/*
 * lru2near::find_victim -- RV64 implementation
 *
 * ABI:
 *   a0 = const uint64_t *timestamp
 *   a1 = uint64_t        number of ways
 *   a2 = uint64_t        last_way
 *   a0 = uint64_t        selected victim way
 *
 * The function uses only caller-saved registers and therefore does not need
 * stack or callee-saved-register management.
 *
 * Policy:
 *   1. Find the two smallest timestamps.
 *   2. Select the candidate whose way index is closest to last_way.
 *   3. If distances are equal, select the older candidate.
 */

    .text
    .align  2
    .globl  find_victim
    .type   find_victim, @function

find_victim:
    /* Defensive behavior for degenerate inputs. */
    beqz    a1, .Lreturn_zero
    li      t1, 1
    beq     a1, t1, .Lreturn_zero

    mv      t0, a0              /* base pointer */
    mv      t1, a1              /* number of ways */
    mv      t2, a2              /* last_way */

    /* Initialize the two oldest candidates with ways 0 and 1. */
    ld      t5, 0(t0)           /* oldest timestamp */
    li      t3, 0               /* oldest way */
    ld      t6, 8(t0)           /* second-oldest timestamp */
    li      t4, 1               /* second-oldest way */

    /* Keep t5 <= t6. Equal timestamps retain the lower way. */
    bgeu    t6, t5, .Lscan_init
    mv      a3, t5
    mv      t5, t6
    mv      t6, a3
    mv      a3, t3
    mv      t3, t4
    mv      t4, a3

.Lscan_init:
    li      a3, 2               /* current way index */

.Lscan:
    bgeu    a3, t1, .Lchoose
    slli    a4, a3, 3           /* byte offset = index * 8 */
    add     a4, t0, a4
    ld      a5, 0(a4)           /* current timestamp */

    /* A new oldest candidate shifts the previous oldest to second-oldest. */
    bgeu    a5, t5, .Lnot_oldest
    mv      t6, t5
    mv      t4, t3
    mv      t5, a5
    mv      t3, a3
    j       .Lnext_way

.Lnot_oldest:
    /* Strict comparison preserves the first candidate on equal timestamps. */
    bgeu    a5, t6, .Lnext_way
    mv      t6, a5
    mv      t4, a3

.Lnext_way:
    addi    a3, a3, 1
    j       .Lscan

.Lchoose:
    /* a3 = abs(oldest_way - last_way). */
    bltu    t3, t2, .Loldest_last_greater
    sub     a3, t3, t2
    j       .Loldest_distance_ready
.Loldest_last_greater:
    sub     a3, t2, t3

.Loldest_distance_ready:
    /* a4 = abs(second_oldest_way - last_way). */
    bltu    t4, t2, .Lsecond_last_greater
    sub     a4, t4, t2
    j       .Lsecond_distance_ready
.Lsecond_last_greater:
    sub     a4, t2, t4

.Lsecond_distance_ready:
    /* <= implements the required tie-break in favor of the older candidate. */
    bleu    a3, a4, .Lreturn_oldest
    mv      a0, t4
    ret

.Lreturn_oldest:
    mv      a0, t3
    ret

.Lreturn_zero:
    li      a0, 0
    ret

    .size   find_victim, .-find_victim
