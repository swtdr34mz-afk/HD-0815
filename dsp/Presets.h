/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
/* The factory content: kits (every voice's switches and knobs, its LFO assignment) and patterns. Our own - the
 * hardware ships with none. */
#pragma once
#include "Pattern.h"

namespace pk
{
struct Kit {
    const char *name;
    float v[NVOICE][NVK];      /* each voice's block, in VKey order (the switches as 0, 1, 2) */
};
extern const Kit FACTORY_KITS[];
extern const int NFACTORY_KITS;
/* a kit into a parameter array (par[NPARAM]): the switches become 0..1 values */
void applyKit(const Kit &k, float *par);
void loadFactoryPatterns(Pattern *p);
} // namespace pk
