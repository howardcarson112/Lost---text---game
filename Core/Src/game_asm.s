    .syntax unified
    .cpu cortex-m4
    .thumb

    .global str_to_lower
    .type str_to_lower, %function
str_to_lower:
    ldrb    r1, [r0]
    cbz     r1, 1f
    sub     r2, r1, #'A'
    cmp     r2, #25
    it      ls
    addls   r1, r1, #32
    strb    r1, [r0], #1
    b       str_to_lower
1:  bx      lr

    .global str_to_upper
    .type str_to_upper, %function
str_to_upper:
    ldrb    r1, [r0]
    cbz     r1, 1f
    sub     r2, r1, #'a'
    cmp     r2, #25
    it      ls
    subls   r1, r1, #32
    strb    r1, [r0], #1
    b       str_to_upper
1:  bx      lr

    .global has_items
    .type has_items, %function
has_items:
    and     r2, r0, r1
    cmp     r2, r1
    ite     eq
    moveq   r0, #1
    movne   r0, #0
    bx      lr
