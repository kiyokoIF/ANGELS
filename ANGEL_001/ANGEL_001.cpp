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

#define FSR_PINKY 	Pin(PORTC, 0)
#define FSR_RING 	Pin(PORTC, 1)
#define FSR_MIDDLE 	Pin(PORTA, 0)
#define FSR_INDEX 	Pin(PORTA, 1)
#define FSR_THUMB 	Pin(PORTA, 2)
#define FSR_PALM 	Pin(PORTA, 3)
#define TEMP_SENS 	Pin(PORTA, 4)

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
		// out[0][i] = 0;
		// out[1][i] = 0;
		// for (int j = 0; j < NUM_OSC; j++) {
		// 	float sig = GetSig(j, ADC_INPUT[j % ADC_CHANNELS]);
		// 	out[0][i] += sig;
		// 	out[1][i] += sig;
		// }

		out[0][i] = 0;
		out[1][i] = 0;
	}
}

int main(void)
{
	hw.Init();

	GPIO led;
	GPIO amp_sd;

	led.Init(Pin(PORTC, 7), GPIO::Mode::OUTPUT);
	amp_sd.Init(Pin(PORTC, 15), GPIO::Mode::OUTPUT);

	hw.SetAudioBlockSize(4);
	hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);

	noise.Init();

	for (int i = 0; i < NUM_OSC; i++) {
		filt[i].Init();
		filt[i].SetFrequency(40.0);
		osc[i].Init(hw.AudioSampleRate());
		osc[i].SetAmp(1.0 / ((float) NUM_OSC));
		osc[i].SetWaveform(osc[i].WAVE_TRI); 
	}

	test.Init(hw.AudioSampleRate());
	test.SetAmp(0.25);
	test.SetWaveform(test.WAVE_SIN);
	test.SetFreq(250);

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

	// Serial Output
	// NOTE: USB logging just doesn't work because I didn't 
	//   attach VBUS to PA9 (will change on future PCB Revs)
	hw.StartLog();  // not hanging inside usb error handler
	hw.PrintLine("Serial Working");

	// Setting up I2C comms for peripherals
	I2CHandle::Config i2c_conf;
	i2c_conf.periph 		= I2CHandle::Config::Peripheral::I2C_2;
    i2c_conf.speed 			= I2CHandle::Config::Speed::I2C_400KHZ;
    i2c_conf.mode 			= I2CHandle::Config::Mode::I2C_MASTER;
    i2c_conf.pin_config.scl = Pin(PORTB, 10);
    i2c_conf.pin_config.sda = Pin(PORTB, 11);

    i2c.Init(i2c_conf);

	if (!accel.Init(&i2c)) {
		while(1);
	}

	for (int i = 0; i < ADC_CHANNELS; i ++) {
		ADC_INPUT[i] = 0.0;
	}

	hw.StartAudio(AudioCallback);
	led.Write(true);
	while (1) {
		accel.Update();

		for (int i = 0; i < ADC_CHANNELS; i ++) {
			ADC_INPUT[i] = (hw.adc.GetFloat(i) * 2.0) - 1.0;
		}
		// System::Delay(1);
	}
}
