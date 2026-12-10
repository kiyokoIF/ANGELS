#include "mxc6655.h"


bool MXC6655::Init(I2CHandle *_i2c, double _weight) {
    i2c = _i2c;

    alert.Init(MXC6655_ALERT_PIN, GPIO::Mode::INPUT);

    weight = _weight;

    X_0 = 0;
    X_1 = 0;
    Y_0 = 0;
    Y_1 = 0;
    Z_0 = 0;
    Z_1 = 0;
    time_at_prev = System::GetNow();
    avg_time = 0;

    // Ensuring that it has the correct Part ID
    buf[0] = MXC6655_REG_DEV_ID;
    i2c->TransmitBlocking(MXC6655_I2CADDR_DEFAULT, buf, 1, TIMEOUT);
    i2c->ReceiveBlocking(MXC6655_I2CADDR_DEFAULT, buf, 1, TIMEOUT);
    if (buf[0] & ~(MXC6655_MASK_DEV_ID)) return false;

    // Setting Range (2g) and power down false
    buf[0] = MXC6655_REG_CONTROL;
	buf[1] = 0b00000000;
	i2c->TransmitBlocking(MXC6655_I2CADDR_DEFAULT, buf, 2, TIMEOUT);

    // Disabling Orientation / Shake interrupts
    buf[0] = MXC6655_REG_OINT_SET;
	buf[1] = 0b00000000;
	i2c->TransmitBlocking(MXC6655_I2CADDR_DEFAULT, buf, 2, TIMEOUT);

    // Disabling TC, enabling data interrupt
    buf[0] = MXC6655_REG_DINT_SET;
	buf[1] = 0b00000001;
	i2c->TransmitBlocking(MXC6655_I2CADDR_DEFAULT, buf, 2, TIMEOUT);

    return true;
}

void MXC6655::Read(uint16_t REG, uint16_t size) {
    buf[0] = REG;
    i2c->TransmitBlocking(MXC6655_I2CADDR_DEFAULT, buf, 1, TIMEOUT);
    i2c->ReceiveBlocking(MXC6655_I2CADDR_DEFAULT, buf, size, TIMEOUT);
}

int16_t MXC6655::byteToInt() {
    int16_t t = buf[0] << 8 | buf[1];
    t = t / 16; // bit shifts >> 4 and maintains 2s complement
    return t;
}

void MXC6655::Update() {
    // Check if data ready?
    // Active Low interrupt pin reset once data is read. 
    // Save I2C time and CPU cycles because I2C is blocking here
    if (alert.Read()) return;

    // Read(MXC6655_REG_DATA_INT, 1);
    // if (!(buf[0] & MXC6655_MASK_DATA_INT)) return;

    uint32_t now = System::GetNow();
    uint32_t time_since = now - time_at_prev;

    // running weighted average read time
    avg_time = (weight * (double) time_since) + ((1.0 - weight) * avg_time);
    time_at_prev = now;

    Read(MXC6655_REG_OUT_X_H, 2);
    X_1 = X_0;
    X_0 = byteToInt();

    Read(MXC6655_REG_OUT_Y_H, 2);
    Y_1 = Y_0;
    Y_0 = byteToInt();

    Read(MXC6655_REG_OUT_Z_H, 2);
    Z_1 = Z_0;
    Z_0 = byteToInt();

    // Resetting data interrupt
    buf[0] = MXC6655_REG_DATA_INT;
	buf[1] = 0x00;
	i2c->TransmitBlocking(MXC6655_I2CADDR_DEFAULT, buf, 2, TIMEOUT);
}

double MXC6655::getX() {
    // uint32_t now = System::GetNow();
    // uint32_t time_since = now - time_at_prev;

    // double a = ((double) time_since) / avg_time;
    // if (a > 1.0) a = 1.0;

    // double X_out = (a * (double)X_0) + ((1.0 - a) * (double)X_1);

    return X_0;
}

double MXC6655::getY() {
    // uint32_t now = System::GetNow();
    // uint32_t time_since = now - time_at_prev;

    // double a = ((double) time_since) / avg_time;
    // if (a > 1.0) a = 1.0;

    // double Y_out = (a * (double)Y_0) + ((1.0 - a) * (double)Y_1);

    return Y_0;
}

double MXC6655::getZ() {
    // uint32_t now = System::GetNow();
    // uint32_t time_since = now - time_at_prev;

    // double a = ((double) time_since) / avg_time;
    // if (a > 1.0) a = 1.0;

    // double Z_out = (a * (double)Z_0) + ((1.0 - a) * (double)Z_1);

    return Z_0;
}