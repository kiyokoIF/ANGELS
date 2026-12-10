#include "daisy_seed.h"
#include "daisysp.h"
#include "per/mxc6655.h"
#include "per/cap1203.h"

#define ADC_CHANNELS 	7	// number of ADC Channels needed 

#define BYTE_TO_BINARY_PATTERN "%c%c%c"
#define BYTE_TO_BINARY(byte)  \
  ((byte) & 0x04 ? '#' : '.'), \
  ((byte) & 0x02 ? '#' : '.'), \
  ((byte) & 0x01 ? '#' : '.') 

#define FSR_PINKY 	Pin(PORTB, 0)
#define FSR_RING 	Pin(PORTC, 5)
#define FSR_MIDDLE 	Pin(PORTC, 4)
#define FSR_INDEX 	Pin(PORTA, 7)
#define FSR_THUMB 	Pin(PORTA, 6)
#define FSR_PALM 	Pin(PORTA, 5)
#define TEMP_SENS 	Pin(PORTB, 1)

#define IDXPNK 	0
#define IDXRNG 	1
#define IDXMID 	2
#define IDXIND 	3
#define IDXTHB 	4
#define IDXPLM 	5
#define IDXTMP 	6

using namespace daisy;
using namespace daisysp;

DaisySeed hw;

I2CHandle i2c;

CAP1203 cap;

MXC6655 accel;

#define NUM_OSC 7

Oscillator osc[NUM_OSC];
Oscillator test;
WhiteNoise noise;
OnePole filt[NUM_OSC];
OnePole outNoiseFilt;

float ADC_INPUT[ADC_CHANNELS];

float root;

float osc_mult[NUM_OSC][2] = {{4.0, 4.5},			///< PINKY (octave or 9th)
							  {18.0/5.0, 16.0/5.0},	///< RING (m7th or m6th)
							  {3.0, 3.0},			///< MIDDLE (5th)
							  {8.0/3.0, 12.0/5.0},	///< INDEX (4th or m3rd)
							  {2.0, 2.25},			///< THUMB (octave or 9th)
							  {1.5, 1.5},			///< FIFTH
							  {1.0, 1.0}};			///< ROOT

float GetSig(int idx, float fsr) {
	float n = filt[idx].Process(noise.Process()) * 0.15;
	float mult = (fsr < 0.0) ? osc_mult[idx][0] : osc_mult[idx][1]; 
	osc[idx].SetFreq(root * (mult + n));
	float sig = osc[idx].Process();
	
	float vol = (fsr * 1.5);
	if (vol > 1.0) vol = 1.0;

	if (idx >= IDXPLM)
		return sig;
	else
		return sig * vol;
	
}

void AudioCallback(AudioHandle::InputBuffer in, AudioHandle::OutputBuffer out, size_t size)
{
	// calculating new root
	root = (((ADC_INPUT[IDXPLM] + 1.0) / 2.0) * 70.0) + 150.0;
	
	for (size_t i = 0; i < size; i++)
	{
		// float testOut = test.Process();
		out[0][i] = 0;
		out[1][i] = 0;
		for (int j = 0; j < NUM_OSC; j++) {
			float sig = GetSig(j, ADC_INPUT[j % ADC_CHANNELS]);
			out[0][i] += sig;
			out[1][i] += sig;
		}


	}
}

int write(int32_t file, uint8_t *ptr, int32_t len)
{
    for (int i = 0; i < len; i++) 
    {
        ITM_SendChar(*ptr++);
    }
    return len;
}

int main(void)
{
	hw.Init();

	GPIO led;
	GPIO amp_sd;

	led.Init(Pin(PORTB, 13), GPIO::Mode::OUTPUT);
	amp_sd.Init(Pin(PORTB, 12), GPIO::Mode::OUTPUT);

	// test.Init(hw.AudioSampleRate());
	// test.SetAmp(0.5);
	// test.SetWaveform(test.WAVE_SIN);
	// test.SetFreq(440.0);

	noise.Init();
	
	for (int i = 0; i < NUM_OSC; i++) {
		filt[i].Init();
		filt[i].SetFrequency(40.0);
		osc[i].Init(hw.AudioSampleRate());
		osc[i].SetAmp(1.0 / ((float) NUM_OSC));
		osc[i].SetWaveform(osc[i].WAVE_TRI); 
	}

	outNoiseFilt.Init();
	outNoiseFilt.SetFrequency(30);

	// Speaker Amp Enabled
	amp_sd.Write(true); 

	// Setting up ADCs
	AdcChannelConfig adc_config[ADC_CHANNELS];
	
	adc_config[0].InitSingle(FSR_PINKY); 	///< FSR1 -- PINKY
	adc_config[1].InitSingle(FSR_RING);		///< FSR2 -- RING
	adc_config[2].InitSingle(FSR_MIDDLE);	///< FSR3 -- MIDDLE
	adc_config[3].InitSingle(FSR_INDEX);	///< FSR4 -- INDEX
	adc_config[4].InitSingle(FSR_THUMB);	///< FSR5 -- THUMB
	adc_config[5].InitSingle(FSR_PALM);		///< FSR6 -- PALM
	adc_config[6].InitSingle(TEMP_SENS);	///< TEMP

	// Initialize the ADC peripheral with that configuration
	hw.adc.Init(adc_config, ADC_CHANNELS);

	// Start the ADC
	hw.adc.Start();	

	// SWD Print Output
	printf("Serial Working\n");

	// Setting up I2C comms for peripherals
	I2CHandle::Config i2c_conf;
	i2c_conf.periph 		= I2CHandle::Config::Peripheral::I2C_1;
    i2c_conf.speed 			= I2CHandle::Config::Speed::I2C_400KHZ;
    i2c_conf.mode 			= I2CHandle::Config::Mode::I2C_MASTER;
    i2c_conf.pin_config.scl = Pin(PORTB, 8);
    i2c_conf.pin_config.sda = Pin(PORTB, 9);

    i2c.Init(i2c_conf);

	// if (!accel.Init(&i2c)) {
	// 	while(1);
	// }
	// printf("MXC6655 Working\n");

	// if (!cap.Init(&i2c)) {
	// 	while(1);
	// }
	// printf("CAP1203 Working\n");

	for (int i = 0; i < ADC_CHANNELS; i ++) {
		ADC_INPUT[i] = 0.0;
	}

	hw.StartAudio(AudioCallback);
	led.Write(true);

	char p[] = "Hello, World\n";

	while (1) {
		// accel.Update();

		write(0, p, 13);

		for (int i = 0; i < ADC_CHANNELS; i ++) {
			ADC_INPUT[i] = (hw.adc.GetFloat(i) * 2.0) - 1.0;
			// ADC_INPUT[i] = 0.5;
		}
		// System::Delay(1);
	}
}
