/*
 * hilbert.c
 *
 *  Created on: Mar 2, 2025
 *      Author: Marcin
 */

#include "hilbert.h"
#include <math.h>
#include <stdint.h>
#include <stdint.h>

#define FILTER_ORDER 4
#define FILTER_LENGTH       21
#define FILTER_DELAY        (FILTER_LENGTH / 2)
#define REFRACTORY_PERIOD   100
#define ENVELOPE_THRESHOLD  800
int32_t BandPassFilter(int32_t ecg_sample);

static float envelope_avg = 0.0f;
static float dynamic_threshold = 0.0f;
static const float alpha = 0.01f;
static int32_t sample_buffer[FILTER_LENGTH];
static uint8_t buffer_index = 0;
static int16_t refractory_counter = 0;
static uint32_t sample_count = 0;

static float hilbert_coeffs[FILTER_LENGTH] = {
/* n = -10 */0.0f,
/* n = -9  */-2.0f / (3.14159f * 9),
/* n = -8  */0.0f,
/* n = -7  */-2.0f / (3.14159f * 7),
/* n = -6  */0.0f,
/* n = -5  */-2.0f / (3.14159f * 5),
/* n = -4  */0.0f,
/* n = -3  */-2.0f / (3.14159f * 3),
/* n = -2  */0.0f,
/* n = -1  */-2.0f / (3.14159f * 1),
/* n =  0  */0.0f,    // centralna próbka
		/* n =  1  */2.0f / (3.14159f * 1),
		/* n =  2  */0.0f,
		/* n =  3  */2.0f / (3.14159f * 3),
		/* n =  4  */0.0f,
		/* n =  5  */2.0f / (3.14159f * 5),
		/* n =  6  */0.0f,
		/* n =  7  */2.0f / (3.14159f * 7),
		/* n =  8  */0.0f,
		/* n =  9  */2.0f / (3.14159f * 9),
		/* n = 10  */0.0f };

void Hilbert_Init(void) {
	for (int i = 0; i < FILTER_LENGTH; i++) {
		sample_buffer[i] = 0;
	}
	buffer_index = 0;
	refractory_counter = 0;
	sample_count = 0;
}

int16_t Hilbert_ProcessSample(int32_t ecg_sample) {
	int32_t filtered_ecg_sample = BandPassFilter(ecg_sample);

	sample_buffer[buffer_index] = filtered_ecg_sample;
	buffer_index = (buffer_index + 1) % FILTER_LENGTH;
	sample_count++;

	if (sample_count < FILTER_LENGTH) {
		return 0;
	}

	float imag = 0.0f;
	uint8_t idx = buffer_index;
	for (int i = 0; i < FILTER_LENGTH; i++) {
		imag += hilbert_coeffs[i] * sample_buffer[idx];
		idx = (idx + 1) % FILTER_LENGTH;
	}

	uint8_t real_index = (buffer_index + FILTER_DELAY) % FILTER_LENGTH;
	float real = (float) sample_buffer[real_index];

	float envelope = sqrtf(real * real + imag * imag);

	const float alpha = 0.01f;
	envelope_avg = (1 - alpha) * envelope_avg + alpha * envelope;

	float dynamic_threshold = envelope_avg * 0.6f;
	if (refractory_counter > 0) {
		refractory_counter--;
	}

	if (envelope > dynamic_threshold && refractory_counter == 0) {
		refractory_counter = REFRACTORY_PERIOD;
		return 1;
	}
	return 0;
}


static const float b[FILTER_ORDER + 1] = { 0.1147f, -0.2293f, 0.0f, 0.1147f };
static const float a[FILTER_ORDER] = { -2.8241f, 2.9559f, -1.4312f, 0.2994f };
static float x_buf[FILTER_ORDER + 1] = {0};
static float y_buf[FILTER_ORDER] = {0};
int32_t BandPassFilter(int32_t ecg_sample)
{
    for (int i = FILTER_ORDER; i > 0; i--) {
        x_buf[i] = x_buf[i - 1];
        y_buf[i - 1] = y_buf[i - 2];
    }
    x_buf[0] = (float)ecg_sample;

    float y_new = b[0] * x_buf[0];
    for (int i = 1; i <= FILTER_ORDER; i++) {
        y_new += b[i] * x_buf[i] - a[i - 1] * y_buf[i - 1];
    }
    y_buf[0] = y_new;
    return (int32_t)y_new;
}
