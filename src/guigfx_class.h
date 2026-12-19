/* SPDX-License-Identifier: MIT */
#ifndef GUIGFX_CLASS_H
#define GUIGFX_CLASS_H

#include <exec/types.h>
#include <intuition/classes.h>

#define GG_VERSION   20
#define GG_REVISION  0
#define GG_DATE      "18.12.2026"

/* The dispatcher and the size of the instance data, for libinit.c. */
IPTR gg_dispatcher(struct IClass *cl, Object *obj, Msg msg);
ULONG gg_data_size(void);
/* Closes guigfx.library if the class opened it. */
void gg_class_cleanup(void);

#endif
