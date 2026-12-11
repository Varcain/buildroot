/* Negative INTER-PROGRAM MPU-isolation test for the Linux personality (Phase 2).
 *
 * Where segv.c writes KERNEL SRAM (0x20000000) — denied by the ARM default map, proving KERNEL
 * isolation — this writes a SIBLING program's pool region, denied by the privileged-only whole-pool
 * BASE MPU region (unpriv-NO). That base-region deny is exactly the Phase-2 inter-program
 * enforcement path, which segv.c never exercises.
 *
 * The program's stack sits inside its own program region, which is at most 512K and aligned to its
 * size; the next 512K boundary above sp — sp rounded down to 512K, plus 512K — therefore lies
 * outside it: another program's region, a dyn_pool or an unmapped pool address, all ungranted to
 * this program. The unprivileged store there raises MemManage; the personality contains it (exit
 * 139) and the shell survives. Board-independent — no pool base is hardcoded (the sibling address
 * is derived from the running sp).
 *
 * `xregion pool` instead walks this program's own dynamic pool upward, one store per 4 KiB, from a
 * block mmap() put there. The first store past the pool's end must fault: the caller checks the
 * reported fault address against the printed start and the pool size it expects.
 *
 * If inter-program isolation were broken the store would return (we'd print the FAILED line) or the
 * kernel itself would fault — both regressions this test catches.
 */
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

int main(int argc, char **argv)
{
	if (argc > 1 && strcmp(argv[1], "pool") == 0) {
		char *p = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		char line[48];

		if (p == MAP_FAILED)
			return 2;
		write(1, line,
		      snprintf(line, sizeof(line), "[xregion] pool walk from 0x%08lx\n",
			       (unsigned long)p));
		/* No libc call from here on: the walk overwrites this pool's allocator headers. */
		for (unsigned long a = ((unsigned long)p + 4095UL) & ~4095UL;; a += 4096UL)
			*(volatile unsigned char *)a = 1;
	}

	unsigned long sp;
	__asm__ volatile("mov %0, sp" : "=r"(sp));
	/* 0x80000 == 512K: the largest program region; regions are aligned to their size. */
	unsigned long region_base = sp & ~0x7FFFFUL;
	volatile unsigned int *sibling = (volatile unsigned int *)(region_base + 0x80000UL);

	write(1, "[xregion] write sibling pool region\n", 36);
	*sibling = 0xdeadbeefu;
	write(1, "[xregion] isolation FAILED\n", 27); /* unreachable if contained */
	return 0;
}
