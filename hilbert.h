#ifndef HILBERT_H
#define HILBERT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes the Hilbert transform–based QRS detection module.
 */
void Hilbert_Init(void);

/**
 * @brief Processes the next ECG sample.
 *
 * This function should be called every time a new sample is received from the hardware
 * (e.g., after ADC conversion to millivolts).
 *
 * @param ecg_sample ECG sample (e.g., in microvolts) as an integer value.
 * @return int16_t Returns 1 if a QRS complex is detected, 0 otherwise.
 */
int16_t Hilbert_ProcessSample(int32_t ecg_sample);


#ifdef __cplusplus
}
#endif

#endif /* HILBERT_H */
