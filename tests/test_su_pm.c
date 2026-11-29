/*
 * test_su_pm.c -- host test for SU_PM_GetListenLockNums return codes.
 * Vendor libsysutils (OEM T32 459686d8 0x49e4, T33 2.0.2.1 520c9037 0x5714): -1 without SU_PM_Init
 * and when the ioctl fails, the count after Init, 0 in legacy mode (config bits 1:0).
 * /dev/zboost is faked with /dev/null via --wrap=open, the ioctl via --wrap=ioctl.
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <fcntl.h>
#include "sysutils/su_pm.h"

static int failures, ioctls, ioctl_fail;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int __real_open(const char *path, int flags, ...);
int __wrap_open(const char *path, int flags, ...)
{
	if (strcmp(path, "/dev/zboost") == 0) return __real_open("/dev/null", flags);
	return -1;
}

int __wrap_ioctl(int fd, unsigned long req, ...)
{
	va_list ap;
	int *arg;

	(void)fd;
	va_start(ap, req);
	arg = va_arg(ap, int *);
	va_end(ap);
	ioctls++;
	if (req != 0xc0087a06ul || ioctl_fail) return -1;
	if (arg[0] == 3) arg[1] = 5;            /* PM_CMD_GET_LOCK_NUMS: 5 locks */
	return 0;
}

int main(void)
{
	int legacy = 1;

	CHECK(SU_PM_GetListenLockNums() == -1);         /* not initialised: vendor -1 */
	CHECK(ioctls == 0);                             /* and no ioctl on an unopened fd */
	CHECK(SU_PM_Init(NULL) == 0);
	CHECK(SU_PM_GetListenLockNums() == 5);
	ioctl_fail = 1;
	CHECK(SU_PM_GetListenLockNums() == -1);         /* ioctl failure: vendor -1 (0x4ab0) */
	ioctl_fail = 0;
	CHECK(SU_PM_DeInit() == 0);
	CHECK(SU_PM_GetListenLockNums() == -1);
	CHECK(SU_PM_Init(&legacy) == 0);
	CHECK(SU_PM_GetListenLockNums() == 0);          /* legacy mode: vendor 0 */
	CHECK(SU_PM_DeInit() == 0);
	if (!failures) printf("OK (0 failures)\n");
	return failures;
}
