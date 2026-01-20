#pragma once

#include "esphome/core/component.h"
#include "esphome/core/automation.h"
#include "esphome/core/gpio.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/i2c/i2c.h"
#include <cmath>
#include <string>

namespace esphome {
namespace icm42670 {

/// Component version
static const char *const ICM42670_VERSION = "1.0.0";

/// ICM-42670-P / ICM-42607-P Register Addresses
static const uint8_t ICM42670_REG_MCLK_RDY = 0x00;       ///< MCLK ready status
static const uint8_t ICM42670_REG_DEVICE_CONFIG = 0x01;  ///< Device configuration
static const uint8_t ICM42670_REG_SIGNAL_PATH_RESET = 0x02;  ///< Signal path reset
static const uint8_t ICM42670_REG_DRIVE_CONFIG1 = 0x03;  ///< Drive configuration
static const uint8_t ICM42670_REG_DRIVE_CONFIG2 = 0x04;  ///< Drive configuration 2
static const uint8_t ICM42670_REG_DRIVE_CONFIG3 = 0x05;  ///< Drive configuration 3
static const uint8_t ICM42670_REG_INT_CONFIG = 0x06;     ///< Interrupt configuration
static const uint8_t ICM42670_REG_TEMP_DATA1 = 0x09;     ///< Temperature data high byte
static const uint8_t ICM42670_REG_TEMP_DATA0 = 0x0A;     ///< Temperature data low byte
static const uint8_t ICM42670_REG_ACCEL_DATA_X1 = 0x0B;  ///< Accel X high byte
static const uint8_t ICM42670_REG_ACCEL_DATA_X0 = 0x0C;  ///< Accel X low byte
static const uint8_t ICM42670_REG_ACCEL_DATA_Y1 = 0x0D;  ///< Accel Y high byte
static const uint8_t ICM42670_REG_ACCEL_DATA_Y0 = 0x0E;  ///< Accel Y low byte
static const uint8_t ICM42670_REG_ACCEL_DATA_Z1 = 0x0F;  ///< Accel Z high byte
static const uint8_t ICM42670_REG_ACCEL_DATA_Z0 = 0x10;  ///< Accel Z low byte
static const uint8_t ICM42670_REG_GYRO_DATA_X1 = 0x11;   ///< Gyro X high byte
static const uint8_t ICM42670_REG_GYRO_DATA_X0 = 0x12;   ///< Gyro X low byte
static const uint8_t ICM42670_REG_GYRO_DATA_Y1 = 0x13;   ///< Gyro Y high byte
static const uint8_t ICM42670_REG_GYRO_DATA_Y0 = 0x14;   ///< Gyro Y low byte
static const uint8_t ICM42670_REG_GYRO_DATA_Z1 = 0x15;   ///< Gyro Z high byte
static const uint8_t ICM42670_REG_GYRO_DATA_Z0 = 0x16;   ///< Gyro Z low byte
static const uint8_t ICM42670_REG_TMST_FSYNCH = 0x17;    ///< Timestamp FSYNC high
static const uint8_t ICM42670_REG_TMST_FSYNCL = 0x18;    ///< Timestamp FSYNC low
static const uint8_t ICM42670_REG_APEX_DATA4 = 0x1D;     ///< APEX data 4 (step count high)
static const uint8_t ICM42670_REG_APEX_DATA5 = 0x1E;     ///< APEX data 5 (step count low)
static const uint8_t ICM42670_REG_PWR_MGMT0 = 0x1F;      ///< Power management 0
static const uint8_t ICM42670_REG_GYRO_CONFIG0 = 0x20;   ///< Gyroscope configuration 0
static const uint8_t ICM42670_REG_ACCEL_CONFIG0 = 0x21;  ///< Accelerometer configuration 0
static const uint8_t ICM42670_REG_TEMP_CONFIG0 = 0x22;   ///< Temperature sensor configuration
static const uint8_t ICM42670_REG_GYRO_CONFIG1 = 0x23;   ///< Gyroscope configuration 1
static const uint8_t ICM42670_REG_ACCEL_CONFIG1 = 0x24;  ///< Accelerometer configuration 1
static const uint8_t ICM42670_REG_APEX_CONFIG0 = 0x25;   ///< APEX configuration 0
static const uint8_t ICM42670_REG_APEX_CONFIG1 = 0x26;   ///< APEX configuration 1
static const uint8_t ICM42670_REG_WOM_CONFIG = 0x27;     ///< Wake on motion configuration
static const uint8_t ICM42670_REG_FIFO_CONFIG1 = 0x28;   ///< FIFO configuration 1
static const uint8_t ICM42670_REG_FIFO_CONFIG2 = 0x29;   ///< FIFO configuration 2
static const uint8_t ICM42670_REG_FIFO_CONFIG3 = 0x2A;   ///< FIFO configuration 3
static const uint8_t ICM42670_REG_INT_SOURCE0 = 0x2B;    ///< Interrupt source 0
static const uint8_t ICM42670_REG_INT_SOURCE1 = 0x2C;    ///< Interrupt source 1
static const uint8_t ICM42670_REG_INT_SOURCE3 = 0x2D;    ///< Interrupt source 3 (WoM)
static const uint8_t ICM42670_REG_INT_SOURCE4 = 0x2E;    ///< Interrupt source 4
static const uint8_t ICM42670_REG_FIFO_LOST_PKT0 = 0x2F; ///< FIFO lost packet count low
static const uint8_t ICM42670_REG_FIFO_LOST_PKT1 = 0x30; ///< FIFO lost packet count high
static const uint8_t ICM42670_REG_APEX_DATA0 = 0x31;     ///< APEX data 0
static const uint8_t ICM42670_REG_APEX_DATA1 = 0x32;     ///< APEX data 1
static const uint8_t ICM42670_REG_APEX_DATA2 = 0x33;     ///< APEX data 2
static const uint8_t ICM42670_REG_APEX_DATA3 = 0x34;     ///< APEX data 3
static const uint8_t ICM42670_REG_INTF_CONFIG0 = 0x35;   ///< Interface configuration 0
static const uint8_t ICM42670_REG_INTF_CONFIG1 = 0x36;   ///< Interface configuration 1
static const uint8_t ICM42670_REG_INT_STATUS_DRDY = 0x39; ///< Data ready interrupt status
static const uint8_t ICM42670_REG_INT_STATUS = 0x3A;     ///< Interrupt status
static const uint8_t ICM42670_REG_INT_STATUS2 = 0x3B;    ///< Interrupt status 2
static const uint8_t ICM42670_REG_INT_STATUS3 = 0x3C;    ///< Interrupt status 3
static const uint8_t ICM42670_REG_FIFO_COUNTH = 0x3D;    ///< FIFO count high byte
static const uint8_t ICM42670_REG_FIFO_COUNTL = 0x3E;    ///< FIFO count low byte
static const uint8_t ICM42670_REG_FIFO_DATA = 0x3F;      ///< FIFO data
static const uint8_t ICM42670_REG_WHO_AM_I = 0x75;       ///< Device identification
static const uint8_t ICM42670_REG_BLK_SEL_W = 0x79;      ///< MREG block select write
static const uint8_t ICM42670_REG_MADDR_W = 0x7A;        ///< MREG address write
static const uint8_t ICM42670_REG_M_W = 0x7B;            ///< MREG data write
static const uint8_t ICM42670_REG_BLK_SEL_R = 0x7C;      ///< MREG block select read
static const uint8_t ICM42670_REG_MADDR_R = 0x7D;        ///< MREG address read
static const uint8_t ICM42670_REG_M_R = 0x7E;            ///< MREG data read

/// MREG1 register addresses (accessed via indirect read/write)
static const uint8_t ICM42670_MREG1_FIFO_CONFIG5 = 0x01;
static const uint8_t ICM42670_MREG1_INT_CONFIG0 = 0x04;
static const uint8_t ICM42670_MREG1_INT_CONFIG1 = 0x05;
static const uint8_t ICM42670_MREG1_SENSOR_CONFIG3 = 0x06;
static const uint8_t ICM42670_MREG1_ST_CONFIG = 0x13;
static const uint8_t ICM42670_MREG1_SELFTEST = 0x14;
static const uint8_t ICM42670_MREG1_INTF_CONFIG6 = 0x23;
static const uint8_t ICM42670_MREG1_INTF_CONFIG10 = 0x25;
static const uint8_t ICM42670_MREG1_INTF_CONFIG7 = 0x28;
static const uint8_t ICM42670_MREG1_OTP_CONFIG = 0x2B;
static const uint8_t ICM42670_MREG1_INT_SOURCE6 = 0x2F;
static const uint8_t ICM42670_MREG1_INT_SOURCE7 = 0x30;
static const uint8_t ICM42670_MREG1_INT_SOURCE8 = 0x31;
static const uint8_t ICM42670_MREG1_INT_SOURCE9 = 0x32;
static const uint8_t ICM42670_MREG1_INT_SOURCE10 = 0x33;
static const uint8_t ICM42670_MREG1_APEX_CONFIG2 = 0x44;
static const uint8_t ICM42670_MREG1_APEX_CONFIG3 = 0x45;
static const uint8_t ICM42670_MREG1_APEX_CONFIG4 = 0x46;
static const uint8_t ICM42670_MREG1_APEX_CONFIG5 = 0x47;
static const uint8_t ICM42670_MREG1_APEX_CONFIG9 = 0x48;
static const uint8_t ICM42670_MREG1_APEX_CONFIG10 = 0x49;
static const uint8_t ICM42670_MREG1_APEX_CONFIG11 = 0x4A;
static const uint8_t ICM42670_MREG1_ACCEL_WOM_X_THR = 0x4B;
static const uint8_t ICM42670_MREG1_ACCEL_WOM_Y_THR = 0x4C;
static const uint8_t ICM42670_MREG1_ACCEL_WOM_Z_THR = 0x4D;
static const uint8_t ICM42670_MREG1_OFFSET_USER0 = 0x4E;
static const uint8_t ICM42670_MREG1_OFFSET_USER1 = 0x4F;
static const uint8_t ICM42670_MREG1_OFFSET_USER2 = 0x50;
static const uint8_t ICM42670_MREG1_OFFSET_USER3 = 0x51;
static const uint8_t ICM42670_MREG1_OFFSET_USER4 = 0x52;
static const uint8_t ICM42670_MREG1_OFFSET_USER5 = 0x53;
static const uint8_t ICM42670_MREG1_OFFSET_USER6 = 0x54;
static const uint8_t ICM42670_MREG1_OFFSET_USER7 = 0x55;
static const uint8_t ICM42670_MREG1_OFFSET_USER8 = 0x56;

/// Device identification values
static const uint8_t ICM42607_CHIP_ID = 0x60;  ///< ICM-42607-P WHO_AM_I value
static const uint8_t ICM42670_CHIP_ID = 0x67;  ///< ICM-42670-P WHO_AM_I value

/// Accelerometer full-scale range options (ACCEL_CONFIG0 bits 6:5)
enum AccelScale : uint8_t {
  ACCEL_SCALE_16G = 0x00,  ///< +/- 16g, 2048 LSB/g
  ACCEL_SCALE_8G = 0x20,   ///< +/- 8g, 4096 LSB/g
  ACCEL_SCALE_4G = 0x40,   ///< +/- 4g, 8192 LSB/g
  ACCEL_SCALE_2G = 0x60,   ///< +/- 2g, 16384 LSB/g
};

/// Gyroscope full-scale range options (GYRO_CONFIG0 bits 6:5)
enum GyroScale : uint8_t {
  GYRO_SCALE_2000DPS = 0x00,  ///< +/- 2000 dps, 16.4 LSB/dps
  GYRO_SCALE_1000DPS = 0x20,  ///< +/- 1000 dps, 32.8 LSB/dps
  GYRO_SCALE_500DPS = 0x40,   ///< +/- 500 dps, 65.5 LSB/dps
  GYRO_SCALE_250DPS = 0x60,   ///< +/- 250 dps, 131.0 LSB/dps
};

/// Accelerometer output data rate options (ACCEL_CONFIG0 bits 3:0)
enum AccelODR : uint8_t {
  ACCEL_ODR_1600HZ = 0x05,     ///< 1600 Hz
  ACCEL_ODR_800HZ = 0x06,      ///< 800 Hz
  ACCEL_ODR_400HZ = 0x07,      ///< 400 Hz
  ACCEL_ODR_200HZ = 0x08,      ///< 200 Hz
  ACCEL_ODR_100HZ = 0x09,      ///< 100 Hz
  ACCEL_ODR_50HZ = 0x0A,       ///< 50 Hz
  ACCEL_ODR_25HZ = 0x0B,       ///< 25 Hz
  ACCEL_ODR_12_5HZ = 0x0C,     ///< 12.5 Hz
  ACCEL_ODR_6_25HZ = 0x0D,     ///< 6.25 Hz
  ACCEL_ODR_3_125HZ = 0x0E,    ///< 3.125 Hz
  ACCEL_ODR_1_5625HZ = 0x0F,   ///< 1.5625 Hz
};

/// Gyroscope output data rate options (GYRO_CONFIG0 bits 3:0)
enum GyroODR : uint8_t {
  GYRO_ODR_1600HZ = 0x05,   ///< 1600 Hz
  GYRO_ODR_800HZ = 0x06,    ///< 800 Hz
  GYRO_ODR_400HZ = 0x07,    ///< 400 Hz
  GYRO_ODR_200HZ = 0x08,    ///< 200 Hz
  GYRO_ODR_100HZ = 0x09,    ///< 100 Hz
  GYRO_ODR_50HZ = 0x0A,     ///< 50 Hz
  GYRO_ODR_25HZ = 0x0B,     ///< 25 Hz
  GYRO_ODR_12_5HZ = 0x0C,   ///< 12.5 Hz
};

/// Accelerometer power mode options (PWR_MGMT0 bits 1:0)
enum AccelPowerMode : uint8_t {
  ACCEL_PWR_OFF = 0x00,       ///< Accelerometer off
  ACCEL_PWR_LOW_POWER = 0x02, ///< Low power mode
  ACCEL_PWR_LOW_NOISE = 0x03, ///< Low noise mode
};

/// Gyroscope power mode options (PWR_MGMT0 bits 3:2)
enum GyroPowerMode : uint8_t {
  GYRO_PWR_OFF = 0x00,      ///< Gyroscope off
  GYRO_PWR_STANDBY = 0x04,  ///< Standby mode
  GYRO_PWR_LOW_NOISE = 0x0C, ///< Low noise mode
};

class ICM42670Component : public PollingComponent, public i2c::I2CDevice {
 public:
  void setup() override;
  void update() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  // Sensor setters
  void set_accel_x_sensor(sensor::Sensor *accel_x_sensor) { accel_x_sensor_ = accel_x_sensor; }
  void set_accel_y_sensor(sensor::Sensor *accel_y_sensor) { accel_y_sensor_ = accel_y_sensor; }
  void set_accel_z_sensor(sensor::Sensor *accel_z_sensor) { accel_z_sensor_ = accel_z_sensor; }
  void set_gyro_x_sensor(sensor::Sensor *gyro_x_sensor) { gyro_x_sensor_ = gyro_x_sensor; }
  void set_gyro_y_sensor(sensor::Sensor *gyro_y_sensor) { gyro_y_sensor_ = gyro_y_sensor; }
  void set_gyro_z_sensor(sensor::Sensor *gyro_z_sensor) { gyro_z_sensor_ = gyro_z_sensor; }
  void set_temperature_sensor(sensor::Sensor *temperature_sensor) { temperature_sensor_ = temperature_sensor; }
  void set_pitch_sensor(sensor::Sensor *pitch_sensor) { pitch_sensor_ = pitch_sensor; }
  void set_roll_sensor(sensor::Sensor *roll_sensor) { roll_sensor_ = roll_sensor; }

  // Configuration setters
  void set_accel_range(AccelScale range) { accel_range_ = range; }
  void set_gyro_range(GyroScale range) { gyro_range_ = range; }
  void set_accel_odr(AccelODR odr) { accel_odr_ = odr; }
  void set_gyro_odr(GyroODR odr) { gyro_odr_ = odr; }
  void set_accel_power_mode(AccelPowerMode mode) { accel_power_mode_ = mode; }
  void set_gyro_power_mode(GyroPowerMode mode) { gyro_power_mode_ = mode; }

  // Accessors for current acceleration values (for binary/text sensors)
  float get_accel_x() const { return last_accel_x_; }
  float get_accel_y() const { return last_accel_y_; }
  float get_accel_z() const { return last_accel_z_; }

  // Callback registration for automation triggers
  void add_on_motion_callback(std::function<void()> &&callback);
  void add_on_orientation_change_callback(std::function<void(const std::string &)> &&callback);

  // Configuration setters for automation triggers
  void set_motion_threshold(float threshold);
  void set_orientation_detection_enabled(bool enabled);

  // Helper for MREG1 indirect register access
  bool read_mreg1_register(uint8_t reg, uint8_t *value);
  bool write_mreg1_register(uint8_t reg, uint8_t value);

 protected:
  // Sensor pointers
  sensor::Sensor *accel_x_sensor_{nullptr};
  sensor::Sensor *accel_y_sensor_{nullptr};
  sensor::Sensor *accel_z_sensor_{nullptr};
  sensor::Sensor *gyro_x_sensor_{nullptr};
  sensor::Sensor *gyro_y_sensor_{nullptr};
  sensor::Sensor *gyro_z_sensor_{nullptr};
  sensor::Sensor *temperature_sensor_{nullptr};
  sensor::Sensor *pitch_sensor_{nullptr};
  sensor::Sensor *roll_sensor_{nullptr};

  // Configuration
  AccelScale accel_range_{ACCEL_SCALE_2G};
  GyroScale gyro_range_{GYRO_SCALE_2000DPS};
  AccelODR accel_odr_{ACCEL_ODR_100HZ};
  GyroODR gyro_odr_{GYRO_ODR_100HZ};
  AccelPowerMode accel_power_mode_{ACCEL_PWR_LOW_NOISE};
  GyroPowerMode gyro_power_mode_{GYRO_PWR_LOW_NOISE};

  // Scaling factors based on configured ranges
  float accel_sensitivity_{16384.0f};  ///< Default: 2g scale (LSB/g)
  float gyro_sensitivity_{16.4f};      ///< Default: 2000 dps scale (LSB/dps)

  // Device identification
  uint8_t chip_id_{0};
  bool is_icm42607_{false};

  // Cached values for derived sensors
  float last_accel_x_{0.0f};
  float last_accel_y_{0.0f};
  float last_accel_z_{0.0f};

  // Trigger callback managers
  CallbackManager<void()> on_motion_callbacks_;
  CallbackManager<void(const std::string &)> on_orientation_change_callbacks_;

  // Motion detection state for triggers
  float motion_threshold_{0.0f};
  bool motion_detection_enabled_{false};
  bool last_motion_state_{false};

  // Orientation detection state for triggers
  bool orientation_detection_enabled_{false};
  std::string last_orientation_{""};

  // Constants for detection (shared with sensor classes)
  static constexpr float GRAVITY_EARTH = 9.80665f;
  static constexpr float ORIENTATION_THRESHOLD = 7.0f;

  // Helper methods
  float get_accel_sensitivity_for_range_(AccelScale range);
  float get_gyro_sensitivity_for_range_(GyroScale range);
};

/// Motion detection binary sensor - detects deviation from gravity
class ICM42670MotionBinarySensor : public binary_sensor::BinarySensor, public Component {
 public:
  void setup() override {}
  void loop() override;
  float get_setup_priority() const override { return setup_priority::DATA - 1.0f; }

  void set_parent(ICM42670Component *parent) { parent_ = parent; }
  void set_threshold(float threshold) { threshold_ = threshold; }

 protected:
  ICM42670Component *parent_{nullptr};
  float threshold_{0.5f};  ///< Motion threshold in m/s^2 deviation from gravity
  bool last_state_{false};

  static constexpr float GRAVITY_EARTH = 9.80665f;
};

/// Orientation detection text sensor - reports device orientation
class ICM42670OrientationTextSensor : public text_sensor::TextSensor, public Component {
 public:
  void setup() override {}
  void loop() override;
  float get_setup_priority() const override { return setup_priority::DATA - 1.0f; }

  void set_parent(ICM42670Component *parent) { parent_ = parent; }

 protected:
  ICM42670Component *parent_{nullptr};
  std::string last_orientation_{""};

  static constexpr float ORIENTATION_THRESHOLD = 7.0f;  ///< ~45 degree threshold in m/s^2
};

/// Wake on Motion binary sensor - hardware-based motion detection via interrupt
class ICM42670WoMBinarySensor : public binary_sensor::BinarySensor, public Component {
 public:
  void setup() override;
  void loop() override;
  float get_setup_priority() const override { return setup_priority::DATA - 1.0f; }

  void set_parent(ICM42670Component *parent) { parent_ = parent; }
  void set_threshold(uint8_t threshold) { threshold_ = threshold; }
  void set_interrupt_pin(InternalGPIOPin *pin) { interrupt_pin_ = pin; }
  void set_interrupt_number(uint8_t num) { interrupt_number_ = num; }

 protected:
  ICM42670Component *parent_{nullptr};
  InternalGPIOPin *interrupt_pin_{nullptr};
  uint8_t threshold_{100};  ///< WoM threshold in mg (1-255), 4mg per LSB
  uint8_t interrupt_number_{1};  ///< Which interrupt pin to use (1 or 2)
  bool last_state_{false};
  uint32_t motion_detected_time_{0};  ///< Timestamp when motion was detected

  bool configure_wom_();
  static void IRAM_ATTR gpio_interrupt_(ICM42670WoMBinarySensor *sensor);
  volatile bool interrupt_triggered_{false};

  static constexpr uint32_t MOTION_HOLD_TIME_MS = 500;  ///< Hold motion state for 500ms
};

/// Trigger for motion detection events (fires on leading edge only)
class OnMotionTrigger : public Trigger<> {
 public:
  explicit OnMotionTrigger(ICM42670Component *parent) {
    parent->add_on_motion_callback([this]() { this->trigger(); });
  }
};

/// Trigger for orientation change events (passes orientation string)
class OnOrientationChangeTrigger : public Trigger<std::string> {
 public:
  explicit OnOrientationChangeTrigger(ICM42670Component *parent) {
    parent->add_on_orientation_change_callback(
        [this](const std::string &orientation) { this->trigger(orientation); });
  }
};

}  // namespace icm42670
}  // namespace esphome
