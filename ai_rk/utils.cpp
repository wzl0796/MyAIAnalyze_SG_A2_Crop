/****************************************************************************
 *
 *    Copyright (c) 2017 - 2018 by Rockchip Corp.  All rights reserved.
 *
 *****************************************************************************/


#include "utils.h"


unsigned char *load_model(const char *filename, int *model_size)
{
	FILE *fp = fopen(filename, "rb");
	if(fp == nullptr) {
		printf("fopen %s fail!\n", filename);
		return NULL;
	}
	fseek(fp, 0, SEEK_END);
	int model_len = ftell(fp);
	unsigned char *model = (unsigned char*)malloc(model_len);
	fseek(fp, 0, SEEK_SET);
	if(model_len != fread(model, 1, model_len, fp)) {
		printf("fread %s fail!\n", filename);
		free(model);
		return NULL;
	}
	*model_size = model_len;
	if(fp) {
		fclose(fp);
	}
	return model;
}



float sigmoid_x(float x)
{

	return 1/(1 +exp(-x));
}


float unsigmoid(float y)
{
	return -1.0 * logf((1.0 / y) - 1.0);
}


int32_t __clip(float val, float min, float max)
{
	float f = val <= min ? min : (val >= max ? max : val);
	return f;
}


uint8_t qnt_f32_to_affine(float f32, uint32_t zp, float scale)
{
	float dst_val = (f32 / scale) + zp;
	uint8_t res = (uint8_t)__clip(dst_val, 0, 255);
	return res;
}


float deqnt_affine_to_f32(uint8_t qnt, uint32_t zp, float scale)
{
	return ((float)qnt - (float)zp) * scale;
}
