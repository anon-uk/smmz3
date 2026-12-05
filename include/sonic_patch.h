#ifndef GUARD_RMZ3_SONIC_PATCH_H
#define GUARD_RMZ3_SONIC_PATCH_H

/*
 * Keeping vanilla .text byte-identical
 * ------------------------------------
 * Many functions in this decomp are still raw `.byte` blobs whose jump tables,
 * literal pools and `bl` offsets assume every function stays at its original
 * ROM address. If any vanilla function changes size, everything after it moves
 * and those blobs jump into garbage.
 *
 * So a modified vanilla function is split in two:
 *   - SONIC_TRAMPOLINE*() emits a stub at the original address, padded to the
 *     original size (taken from the matching vanilla build), that jumps to
 *   - the new implementation, marked SONIC_PATCH, which the linker places in
 *     .sonic_text after .rodata.
 *
 * The stub keeps r0-r3 and lr intact, so the new function returns straight to
 * the original caller. `pop {pc}` stays in Thumb state on ARMv4T.
 */

#define SONIC_PATCH __attribute__((section(".sonic_text")))

#define SONIC_TRAMPOLINE_BODY(name, target, size) \
  "\t.pushsection .text\n"                        \
  "\t.align 2, 0\n"                               \
  "\t.thumb\n"                                    \
  "\t.thumb_func\n" #name ":\n"                   \
  "\tpush {r0, r1}\n"                             \
  "\tldr r0, 1f\n"                                \
  "\tstr r0, [sp, #4]\n"                          \
  "\tpop {r0, pc}\n"                              \
  "\t.align 2, 0\n"                               \
  "1:\t.4byte " #target "\n"                      \
  "\t.space " #size " - 12\n"                     \
  "\t.popsection\n"

// Stub for a function that is visible to other files
#define SONIC_TRAMPOLINE_GLOBAL(name, target, size) asm(".global " #name "\n" SONIC_TRAMPOLINE_BODY(name, target, size))

// Stub for a function that is only used in its own file (was `static`)
#define SONIC_TRAMPOLINE_LOCAL(name, target, size) asm(SONIC_TRAMPOLINE_BODY(name, target, size))

#endif  // GUARD_RMZ3_SONIC_PATCH_H
