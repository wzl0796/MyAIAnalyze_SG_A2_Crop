/****************************************************************************
 *
 *    Copyright (c) 2017 - 2018 by Rockchip Corp.  All rights reserved.
 *
 *****************************************************************************/

#include <iostream>
#include <stdint.h>
#include "dirent.h"
#include <math.h>

unsigned char *load_model(const char *filename, int *model_size);

float sigmoid_x(float x);

float unsigmoid(float y);


int32_t __clip(float val, float min, float max);


uint8_t qnt_f32_to_affine(float f32, uint32_t zp, float scale);


float deqnt_affine_to_f32(uint8_t qnt, uint32_t zp, float scale);
