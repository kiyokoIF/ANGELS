# ANGEL_001

a drone instrument to be played with hands clasped together

<img src="media/pic.png" width="500px">

## controls
there are 6 force sensitive resistors which make up the main controls of the instrument, one for each finger and one for your palm. the palm fsr controls the root note of the instrument. this note is always playing as a constant drone. each finger selects from 2 possible notes for its voice. a hard press selects one, a light press selects the other. the harder or lighter you press, the louder that voice is. sound is produced by a surface transducer which turns the whole instrument into a speaker. the tactile, numbing result of the sonic vibrations over a long period of time is an unintended but fortuitous side-effect. 
## experiments & issues
I made my own force sensitive resistors with velostat. Velostat is a material which changes resistance with pressure. The more pressure the less resistance. We can take advantage of this to make pressure sensors. This is achieved by interlacing 2 sets of tracks into fingers (but never touching). We then lay a piece of velostat over that and adhere the two together. This is how my force sensitive resistors are made. The flex PCBs that make up those fingers are manufactured at JLCPCB but I had PCB etched my own versions with ferric chloride. The only problem is that the plastic which the etched copper was attached to was not heat resistant-enough to withstand soldering. I could have theoretically done more to make them work but I ordered backups from JLC for a reason. 

I ran into some significant issues which required an entire PCB revision and almost prevented the completion of the project. On the first version of the board, the low-dropout voltage regulator (LP2985) I chose did not supply enough power to the speaker amplifier (PAM8302). The IC could only supply 150mA to a required 1A, an order of magnitude difference. This caused significant issues with my speaker and my codec as neither was powered adequately. A replacement part was found (providing up to 650mA) which was unfortunately still not enough. Additionally, the DC blocking cap for the input of the speaker amp was not working correctly which sent massive power through my speaker causing it to heat up significantly. 

To solve this, I did a PCB revision replacing my low-dropout regulator with an AZ1117 and my speaker amplifier with a MAX98306. Additionally, I added VBUS_SENSING to my USB domain through a simple resistor divider following STM32 AN4879 (this will be relevant very soon). The problem arises when I ordered a different LDO (with better dropout voltage) and forgot to check the pinout of it. This resulted in me shorting USB VBUS to GND. This fried the USB power domain of my MCU as it was connected unbuffered to VBUS through the resistor divider mentioned earlier. For several days, I was unable to detect or program the MCU over USB. I almost gave up completely on the project thinking that I had completely fried my MCU. Thankfully, this was not the case. In my PCB revision, I also added a JTAG debugging header which allowed me to program the MCU over serial wire debug. The USB domain of the chip is still fried and does not work, however it is not important to the operation of the instrument once programmed. 

There are some issues that have remained unsolved. I had envisioned 2 other sensors to be used: an accelerometer (MXC6655) and a capacitive touch sensor (CAP1203). Both are connected over I2C. With the accelerometer, I was able to connect and read data on the first version but not the second. With the capacitive touch sensor, I was not able to connect on the first version and was able to connect but not read data on the second version. These sensors would have added nice flavor to the controls but are ultimately extra to the main controls and goals. 
## github repo
[github](https://github.com/kiyokoIF/ANGELS) (this markdown will be included as the README.md for the ANGEL_001 repo)




