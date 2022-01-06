/*
 * Copyright (c) 2022, Qualcomm Innovation Center, Inc. All rights reserved.

 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <common.h>
#include <image.h>

static int ath_get_current_fw_version(unsigned int *fw_version)
{
	char buf[4];
	char *p = NULL;

	int i = getenv_r(STR_ROLLBACK_VERSION, buf, sizeof(buf));
	if (i < 0)
		return ANTI_ROLLBACK_DISENABLED;

	*fw_version = simple_strtoul(buf, &p, 10);

	return 0;
}

static int ath_set_current_fw_version(unsigned int version)
{
	char buf[5];

	printf("set anti rollback version\n");
	snprintf (buf, sizeof(buf), "%d", version);
	setenv(STR_ROLLBACK_VERSION, buf);
	return saveenv();
}

anti_rollback_head_t ar_head;

int ath_anti_rollback(u32 k_addr, image_header_t *hdr)
{
	anti_rollback_head_t *ar_hdr = &ar_head;
	unsigned int cur_version = 0;
	unsigned int new_version = 0;
	u32 ar_magic;
	int ret = 0;

	u32 k_len = ntohl(hdr->ih_size) + sizeof(*hdr);
	ulong ar_addr = (k_addr + k_len);
	/* Copy header for anti-rollback */
#ifdef CONFIG_HAS_DATAFLASH
	if (addr_dataflash(ar_addr)) {
		read_dataflash(ar_addr, sizeof(anti_rollback_head_t), (char *)&ar_head);
	} else
#endif
	{
		memmove (&ar_head, (char *)(ar_addr), sizeof(anti_rollback_head_t));
	}

	ar_magic = ntohl(ar_hdr->magic);
	new_version = ntohl(ar_hdr->version);
	if (ntohl(ar_magic) != IH_AR_MAGIC || new_version < 0) {
		printf("The image version number is wrong!\n");
		return 1;
	}

	ret = ath_get_current_fw_version(&cur_version);
	if (ret == ANTI_ROLLBACK_DISENABLED)
		goto update;

        if (new_version < cur_version) {
		printf ("The image is too old! You should upgrade the latest image!\n");
		return 1;
	}

update:
	if (new_version > cur_version) {
		ath_set_current_fw_version(new_version);
	}

	return 0;
}

