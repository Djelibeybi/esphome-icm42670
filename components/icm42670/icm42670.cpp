#include "icm42670.h"
#include "esphome/core/log.h"
#include "esphome/core/hal.h"
#include <cmath>

namespace esphome {
namespace icm42670 {

static const char *const TAG = "icm42670";

/// Standard gravity constant for acceleration conversion
static const float GRAVITY_EARTH = 9.80665f;

/// Radians to degrees conversion factor
static const float RAD_TO_DEG = 57.295779513f;

float ICM42670Component::get_accel_sensitivity_for_range_(AccelScale range) {
  switch (range) {
    case AccelScale::ACCEL_SCALE_2G:
      return 16384.0f;  // LSB/g
    case AccelScale::ACCEL_SCALE_4G:
      return 8192.0f;
    case AccelScale::ACCEL_SCALE_8G:
      return 4096.0f;
    case AccelScale::ACCEL_SCALE_16G:
      return 2048.0f;
    default:
      return 16384.0f;
  }
}

float ICM42670Component::get_gyro_sensitivity_for_range_(GyroScale range) {
  switch (range) {
    case GyroScale::GYRO_SCALE_250DPS:
      return 131.0f;  // LSB/dps
    case GyroScale::GYRO_SCALE_500DPS:
      return 65.5f;
    case GyroScale::GYRO_SCALE_1000DPS:
      return 32.8f;
    case GyroScale::GYRO_SCALE_2000DPS:
      return 16.4f;
    default:
      return 16.4f;
  }
}

bool ICM42670Component::read_mreg1_register(uint8_t reg, uint8_t *value) {
  // MREG1 indirect register read procedure:
  // 1. Write block select = 0 (MREG1) to BLK_SEL_R
  // 2. Write register address to MADDR_R
  // 3. Wait ~10us
  // 4. Read data from M_R

  if (!this->write_byte(ICM42670_REG_BLK_SEL_R, 0x00)) {
    return false;
  }
  if (!this->write_byte(ICM42670_REG_MADDR_R, reg)) {
    return false;
  }
  delayMicroseconds(10);
  return this->read_byte(ICM42670_REG_M_R, value);
}

bool ICM42670Component::write_mreg1_register(uint8_t reg, uint8_t value) {
  // MREG1 indirect register write procedure:
  // 1. Write block select = 0 (MREG1) to BLK_SEL_W
  // 2. Write register address to MADDR_W
  // 3. Write data to M_W
  // 4. Wait ~10us

  if (!this->write_byte(ICM42670_REG_BLK_SEL_W, 0x00)) {
    return false;
  }
  if (!this->write_byte(ICM42670_REG_MADDR_W, reg)) {
    return false;
  }
  if (!this->write_byte(ICM42670_REG_M_W, value)) {
    return false;
  }
  delayMicroseconds(10);
  return true;
}

void ICM42670Component::setup() {
  ESP_LOGI(TAG, "ICM42670 component version %s", ICM42670_VERSION);
  ESP_LOGI(TAG, "Setting up ICM42670...");

  // Following Espressif's official driver approach: verify device ID first with retries
  // (no soft reset - the official driver doesn't do one)
  const int max_retries = 5;
  bool id_read_success = false;

  for (int retry = 0; retry < max_retries; retry++) {
    if (this->read_byte(ICM42670_REG_WHO_AM_I, &this->chip_id_)) {
      if (this->chip_id_ == ICM42607_CHIP_ID || this->chip_id_ == ICM42670_CHIP_ID) {
        id_read_success = true;
        break;
      }
      ESP_LOGD(TAG, "WHO_AM_I read 0x%02X on attempt %d", this->chip_id_, retry + 1);
    }
    delay(10);
  }

  if (!id_read_success) {
    ESP_LOGE(TAG, "Failed to read valid WHO_AM_I after %d attempts (last value: 0x%02X, expected 0x%02X or 0x%02X)",
             max_retries, this->chip_id_, ICM42607_CHIP_ID, ICM42670_CHIP_ID);
    this->mark_failed();
    return;
  }

  if (this->chip_id_ == ICM42607_CHIP_ID) {
    ESP_LOGI(TAG, "Detected ICM-42607-P (WHO_AM_I: 0x%02X)", this->chip_id_);
    this->is_icm42607_ = true;
  } else if (this->chip_id_ == ICM42670_CHIP_ID) {
    ESP_LOGI(TAG, "Detected ICM-42670-P (WHO_AM_I: 0x%02X)", this->chip_id_);
    this->is_icm42607_ = false;
  }

  // Configure gyroscope: scale and ODR from config
  // GYRO_CONFIG0: [7:reserved][6:5 FS_SEL][4:reserved][3:0 ODR]
  uint8_t gyro_config0 = static_cast<uint8_t>(this->gyro_range_) | static_cast<uint8_t>(this->gyro_odr_);
  if (!this->write_byte(ICM42670_REG_GYRO_CONFIG0, gyro_config0)) {
    ESP_LOGE(TAG, "Failed to configure gyroscope");
    this->mark_failed();
    return;
  }
  this->gyro_sensitivity_ = this->get_gyro_sensitivity_for_range_(this->gyro_range_);

  // Configure accelerometer: scale and ODR from config
  // ACCEL_CONFIG0: [7:reserved][6:5 FS_SEL][4:reserved][3:0 ODR]
  uint8_t accel_config0 = static_cast<uint8_t>(this->accel_range_) | static_cast<uint8_t>(this->accel_odr_);
  if (!this->write_byte(ICM42670_REG_ACCEL_CONFIG0, accel_config0)) {
    ESP_LOGE(TAG, "Failed to configure accelerometer");
    this->mark_failed();
    return;
  }
  this->accel_sensitivity_ = this->get_accel_sensitivity_for_range_(this->accel_range_);

  // Configure temperature sensor (optional, enable DLPF)
  // TEMP_CONFIG0: Default is fine (DLPF disabled, ODR = accel ODR)

  // Enable accelerometer and gyroscope via PWR_MGMT0
  // PWR_MGMT0: [7:reserved][6:5:temp_dis,idle][4:reserved][3:2 GYRO_MODE][1:0 ACCEL_MODE]
  uint8_t pwr_mgmt0 = static_cast<uint8_t>(this->accel_power_mode_) | static_cast<uint8_t>(this->gyro_power_mode_);
  if (!this->write_byte(ICM42670_REG_PWR_MGMT0, pwr_mgmt0)) {
    ESP_LOGE(TAG, "Failed to enable sensors");
    this->mark_failed();
    return;
  }

  // Wait for sensors to stabilize (per datasheet, gyro needs 45ms for LN mode)
  delay(50);

  ESP_LOGI(TAG, "ICM42670 initialized successfully");
}

void ICM42670Component::update() {
  // Read all sensor data in one burst read
  // Starting from TEMP_DATA1 (0x09): 2 bytes temp, 6 bytes accel, 6 bytes gyro = 14 bytes
  uint8_t data[14];
  if (!this->read_bytes(ICM42670_REG_TEMP_DATA1, data, 14)) {
    ESP_LOGW(TAG, "Failed to read sensor data");
    this->status_set_warning();
    return;
  }
  this->status_clear_warning();

  // Parse temperature (registers 0x09-0x0A, big-endian)
  // Temperature = (TEMP_DATA / 128) + 25
  int16_t raw_temp = (static_cast<int16_t>(data[0]) << 8) | data[1];
  float temperature = (static_cast<float>(raw_temp) / 128.0f) + 25.0f;

  // Parse accelerometer data (registers 0x0B-0x10, big-endian)
  int16_t raw_accel_x = (static_cast<int16_t>(data[2]) << 8) | data[3];
  int16_t raw_accel_y = (static_cast<int16_t>(data[4]) << 8) | data[5];
  int16_t raw_accel_z = (static_cast<int16_t>(data[6]) << 8) | data[7];

  // Convert to m/s^2
  float accel_x = (static_cast<float>(raw_accel_x) / this->accel_sensitivity_) * GRAVITY_EARTH;
  float accel_y = (static_cast<float>(raw_accel_y) / this->accel_sensitivity_) * GRAVITY_EARTH;
  float accel_z = (static_cast<float>(raw_accel_z) / this->accel_sensitivity_) * GRAVITY_EARTH;

  // Cache accel values for derived sensors (motion detection, orientation)
  this->last_accel_x_ = accel_x;
  this->last_accel_y_ = accel_y;
  this->last_accel_z_ = accel_z;

  // Parse gyroscope data (registers 0x11-0x16, big-endian)
  int16_t raw_gyro_x = (static_cast<int16_t>(data[8]) << 8) | data[9];
  int16_t raw_gyro_y = (static_cast<int16_t>(data[10]) << 8) | data[11];
  int16_t raw_gyro_z = (static_cast<int16_t>(data[12]) << 8) | data[13];

  // Convert to degrees per second
  float gyro_x = static_cast<float>(raw_gyro_x) / this->gyro_sensitivity_;
  float gyro_y = static_cast<float>(raw_gyro_y) / this->gyro_sensitivity_;
  float gyro_z = static_cast<float>(raw_gyro_z) / this->gyro_sensitivity_;

  // Calculate pitch and roll from accelerometer (gravity vector)
  // Pitch: rotation around Y axis (nose up/down)
  // Roll: rotation around X axis (bank left/right)
  float pitch = std::atan2(accel_x, std::sqrt(accel_y * accel_y + accel_z * accel_z)) * RAD_TO_DEG;
  float roll = std::atan2(accel_y, std::sqrt(accel_x * accel_x + accel_z * accel_z)) * RAD_TO_DEG;

  ESP_LOGV(TAG, "Accel: X=%.2f Y=%.2f Z=%.2f m/s^2", accel_x, accel_y, accel_z);
  ESP_LOGV(TAG, "Gyro: X=%.2f Y=%.2f Z=%.2f dps", gyro_x, gyro_y, gyro_z);
  ESP_LOGV(TAG, "Pitch: %.1f Roll: %.1f deg", pitch, roll);
  ESP_LOGV(TAG, "Temp: %.1f C", temperature);

  // Publish sensor values
  if (this->accel_x_sensor_ != nullptr)
    this->accel_x_sensor_->publish_state(accel_x);
  if (this->accel_y_sensor_ != nullptr)
    this->accel_y_sensor_->publish_state(accel_y);
  if (this->accel_z_sensor_ != nullptr)
    this->accel_z_sensor_->publish_state(accel_z);

  if (this->gyro_x_sensor_ != nullptr)
    this->gyro_x_sensor_->publish_state(gyro_x);
  if (this->gyro_y_sensor_ != nullptr)
    this->gyro_y_sensor_->publish_state(gyro_y);
  if (this->gyro_z_sensor_ != nullptr)
    this->gyro_z_sensor_->publish_state(gyro_z);

  if (this->temperature_sensor_ != nullptr)
    this->temperature_sensor_->publish_state(temperature);

  if (this->pitch_sensor_ != nullptr)
    this->pitch_sensor_->publish_state(pitch);
  if (this->roll_sensor_ != nullptr)
    this->roll_sensor_->publish_state(roll);
}

void ICM42670Component::dump_config() {
  ESP_LOGCONFIG(TAG, "ICM42670:");
  LOG_I2C_DEVICE(this);
  if (this->is_failed()) {
    ESP_LOGE(TAG, "Communication with ICM42670 failed!");
  }

  ESP_LOGCONFIG(TAG, "  Chip: %s (WHO_AM_I: 0x%02X)",
                this->is_icm42607_ ? "ICM-42607-P" : "ICM-42670-P", this->chip_id_);

  // Log configuration
  const char *accel_range_str;
  switch (this->accel_range_) {
    case AccelScale::ACCEL_SCALE_2G: accel_range_str = "2G"; break;
    case AccelScale::ACCEL_SCALE_4G: accel_range_str = "4G"; break;
    case AccelScale::ACCEL_SCALE_8G: accel_range_str = "8G"; break;
    case AccelScale::ACCEL_SCALE_16G: accel_range_str = "16G"; break;
    default: accel_range_str = "Unknown"; break;
  }

  const char *gyro_range_str;
  switch (this->gyro_range_) {
    case GyroScale::GYRO_SCALE_250DPS: gyro_range_str = "250 DPS"; break;
    case GyroScale::GYRO_SCALE_500DPS: gyro_range_str = "500 DPS"; break;
    case GyroScale::GYRO_SCALE_1000DPS: gyro_range_str = "1000 DPS"; break;
    case GyroScale::GYRO_SCALE_2000DPS: gyro_range_str = "2000 DPS"; break;
    default: gyro_range_str = "Unknown"; break;
  }

  const char *accel_pwr_str;
  switch (this->accel_power_mode_) {
    case AccelPowerMode::ACCEL_PWR_OFF: accel_pwr_str = "Off"; break;
    case AccelPowerMode::ACCEL_PWR_LOW_POWER: accel_pwr_str = "Low Power"; break;
    case AccelPowerMode::ACCEL_PWR_LOW_NOISE: accel_pwr_str = "Low Noise"; break;
    default: accel_pwr_str = "Unknown"; break;
  }

  const char *gyro_pwr_str;
  switch (this->gyro_power_mode_) {
    case GyroPowerMode::GYRO_PWR_OFF: gyro_pwr_str = "Off"; break;
    case GyroPowerMode::GYRO_PWR_STANDBY: gyro_pwr_str = "Standby"; break;
    case GyroPowerMode::GYRO_PWR_LOW_NOISE: gyro_pwr_str = "Low Noise"; break;
    default: gyro_pwr_str = "Unknown"; break;
  }

  ESP_LOGCONFIG(TAG, "  Accelerometer Range: %s", accel_range_str);
  ESP_LOGCONFIG(TAG, "  Accelerometer Power Mode: %s", accel_pwr_str);
  ESP_LOGCONFIG(TAG, "  Gyroscope Range: %s", gyro_range_str);
  ESP_LOGCONFIG(TAG, "  Gyroscope Power Mode: %s", gyro_pwr_str);

  LOG_UPDATE_INTERVAL(this);
  LOG_SENSOR("  ", "Acceleration X", this->accel_x_sensor_);
  LOG_SENSOR("  ", "Acceleration Y", this->accel_y_sensor_);
  LOG_SENSOR("  ", "Acceleration Z", this->accel_z_sensor_);
  LOG_SENSOR("  ", "Gyroscope X", this->gyro_x_sensor_);
  LOG_SENSOR("  ", "Gyroscope Y", this->gyro_y_sensor_);
  LOG_SENSOR("  ", "Gyroscope Z", this->gyro_z_sensor_);
  LOG_SENSOR("  ", "Temperature", this->temperature_sensor_);
  LOG_SENSOR("  ", "Pitch", this->pitch_sensor_);
  LOG_SENSOR("  ", "Roll", this->roll_sensor_);

  // Log automation trigger configuration
  if (this->motion_detection_enabled_) {
    ESP_LOGCONFIG(TAG, "  Motion Trigger: threshold=%.2f m/s^2", this->motion_threshold_);
  }
  if (this->orientation_detection_enabled_) {
    ESP_LOGCONFIG(TAG, "  Orientation Change Trigger: enabled");
  }
}

void ICM42670Component::add_on_motion_callback(std::function<void()> &&callback) {
  this->on_motion_callbacks_.add(std::move(callback));
}

void ICM42670Component::add_on_orientation_change_callback(
    std::function<void(const std::string &)> &&callback) {
  this->on_orientation_change_callbacks_.add(std::move(callback));
}

void ICM42670Component::set_motion_threshold(float threshold) {
  this->motion_threshold_ = threshold;
  this->motion_detection_enabled_ = true;
}

void ICM42670Component::set_orientation_detection_enabled(bool enabled) {
  this->orientation_detection_enabled_ = enabled;
}

void ICM42670Component::loop() {
  // Motion detection for automation triggers (if enabled via on_motion)
  if (this->motion_detection_enabled_) {
    float ax = this->last_accel_x_;
    float ay = this->last_accel_y_;
    float az = this->last_accel_z_;

    // Calculate magnitude of acceleration vector
    float magnitude = std::sqrt(ax * ax + ay * ay + az * az);

    // Calculate deviation from expected gravity
    float deviation = std::abs(magnitude - GRAVITY_EARTH);

    // Motion detected if deviation exceeds threshold
    bool motion = deviation > this->motion_threshold_;

    // Only fire callback on leading edge (transition to motion)
    if (motion && !this->last_motion_state_) {
      ESP_LOGD(TAG, "Motion trigger: magnitude=%.2f m/s^2, deviation=%.2f, threshold=%.2f",
               magnitude, deviation, this->motion_threshold_);
      this->on_motion_callbacks_.call();
    }
    this->last_motion_state_ = motion;
  }

  // Orientation detection for automation triggers (if enabled via on_orientation_change)
  if (this->orientation_detection_enabled_) {
    float ax = this->last_accel_x_;
    float ay = this->last_accel_y_;
    float az = this->last_accel_z_;

    // Determine orientation based on which axis has the dominant gravity component
    std::string orientation;

    if (az > ORIENTATION_THRESHOLD) {
      orientation = "face_up";
    } else if (az < -ORIENTATION_THRESHOLD) {
      orientation = "face_down";
    } else if (ax > ORIENTATION_THRESHOLD) {
      orientation = "portrait";
    } else if (ax < -ORIENTATION_THRESHOLD) {
      orientation = "portrait_inverted";
    } else if (ay > ORIENTATION_THRESHOLD) {
      orientation = "landscape_right";
    } else if (ay < -ORIENTATION_THRESHOLD) {
      orientation = "landscape_left";
    } else {
      orientation = "unknown";
    }

    // Only fire callback on orientation change
    if (orientation != this->last_orientation_) {
      ESP_LOGD(TAG, "Orientation trigger: %s -> %s",
               this->last_orientation_.empty() ? "(initial)" : this->last_orientation_.c_str(),
               orientation.c_str());
      this->last_orientation_ = orientation;
      this->on_orientation_change_callbacks_.call(orientation);
    }
  }
}

// Motion Binary Sensor implementation
void ICM42670MotionBinarySensor::loop() {
  if (this->parent_ == nullptr)
    return;

  // Get current acceleration values
  float ax = this->parent_->get_accel_x();
  float ay = this->parent_->get_accel_y();
  float az = this->parent_->get_accel_z();

  // Calculate magnitude of acceleration vector
  float magnitude = std::sqrt(ax * ax + ay * ay + az * az);

  // Calculate deviation from expected gravity
  float deviation = std::abs(magnitude - GRAVITY_EARTH);

  // Motion detected if deviation exceeds threshold
  bool motion = deviation > this->threshold_;

  // Only publish if state changed
  if (motion != this->last_state_) {
    ESP_LOGV(TAG, "Motion %s: magnitude=%.2f m/s^2, deviation=%.2f, threshold=%.2f",
             motion ? "DETECTED" : "cleared", magnitude, deviation, this->threshold_);
    this->last_state_ = motion;
    this->publish_state(motion);
  }
}

// Orientation Text Sensor implementation
void ICM42670OrientationTextSensor::loop() {
  if (this->parent_ == nullptr)
    return;

  // Get current acceleration values
  float ax = this->parent_->get_accel_x();
  float ay = this->parent_->get_accel_y();
  float az = this->parent_->get_accel_z();

  // Determine orientation based on which axis has the dominant gravity component
  std::string orientation;

  if (az > ORIENTATION_THRESHOLD) {
    orientation = "face_up";
  } else if (az < -ORIENTATION_THRESHOLD) {
    orientation = "face_down";
  } else if (ax > ORIENTATION_THRESHOLD) {
    orientation = "portrait";
  } else if (ax < -ORIENTATION_THRESHOLD) {
    orientation = "portrait_inverted";
  } else if (ay > ORIENTATION_THRESHOLD) {
    orientation = "landscape_right";
  } else if (ay < -ORIENTATION_THRESHOLD) {
    orientation = "landscape_left";
  } else {
    orientation = "unknown";
  }

  // Only publish if orientation changed
  if (orientation != this->last_orientation_) {
    this->last_orientation_ = orientation;
    this->publish_state(orientation);
  }
}

// Wake on Motion Binary Sensor implementation
void IRAM_ATTR ICM42670WoMBinarySensor::gpio_interrupt_(ICM42670WoMBinarySensor *sensor) {
  sensor->interrupt_triggered_ = true;
}

void ICM42670WoMBinarySensor::setup() {
  if (this->parent_ == nullptr || this->interrupt_pin_ == nullptr) {
    ESP_LOGE(TAG, "WoM sensor not properly configured");
    this->mark_failed();
    return;
  }

  // Configure the interrupt pin
  this->interrupt_pin_->setup();
  this->interrupt_pin_->attach_interrupt(
      ICM42670WoMBinarySensor::gpio_interrupt_, this, gpio::INTERRUPT_RISING_EDGE);

  // Configure Wake on Motion on the sensor
  if (!this->configure_wom_()) {
    ESP_LOGE(TAG, "Failed to configure Wake on Motion");
    this->mark_failed();
    return;
  }

  ESP_LOGI(TAG, "WoM configured: threshold=%d (4mg/LSB = %dmg), INT%d",
           this->threshold_, this->threshold_ * 4, this->interrupt_number_);

  // Publish initial state
  this->publish_state(false);
}

bool ICM42670WoMBinarySensor::configure_wom_() {
  // ICM42670 WoM Configuration Procedure:
  // 1. Set WoM thresholds in MREG1 registers
  // 2. Configure WOM_CONFIG register
  // 3. Enable WoM interrupt in INT_SOURCE1 or INT_SOURCE3
  // 4. Configure interrupt output

  // Write WoM X, Y, Z thresholds (MREG1 registers, 4mg per LSB)
  if (!this->parent_->write_mreg1_register(ICM42670_MREG1_ACCEL_WOM_X_THR, this->threshold_)) {
    ESP_LOGE(TAG, "Failed to write WoM X threshold");
    return false;
  }
  if (!this->parent_->write_mreg1_register(ICM42670_MREG1_ACCEL_WOM_Y_THR, this->threshold_)) {
    ESP_LOGE(TAG, "Failed to write WoM Y threshold");
    return false;
  }
  if (!this->parent_->write_mreg1_register(ICM42670_MREG1_ACCEL_WOM_Z_THR, this->threshold_)) {
    ESP_LOGE(TAG, "Failed to write WoM Z threshold");
    return false;
  }

  // Configure WOM_CONFIG register
  // Bit 3: WOM_INT_DUR (0=first event triggers, 1=needs consecutive samples)
  // Bit 2: WOM_INT_MODE (0=AND, 1=OR logic for axes)
  // Bits 1:0: WOM_MODE (00=disable, 01=initial sample as reference, 10=previous sample as reference)
  uint8_t wom_config = 0x05;  // WOM_INT_MODE=OR, WOM_MODE=01 (initial reference)
  if (!this->parent_->write_byte(ICM42670_REG_WOM_CONFIG, wom_config)) {
    ESP_LOGE(TAG, "Failed to configure WOM_CONFIG");
    return false;
  }

  // Configure interrupt routing
  // INT_SOURCE1: Bit 0 = WOM_X, Bit 1 = WOM_Y, Bit 2 = WOM_Z routed to INT1
  // INT_SOURCE3: Bit 0 = WOM_X, Bit 1 = WOM_Y, Bit 2 = WOM_Z routed to INT2
  uint8_t int_source = 0x07;  // Enable WOM on all axes
  if (this->interrupt_number_ == 2) {
    if (!this->parent_->write_byte(ICM42670_REG_INT_SOURCE3, int_source)) {
      return false;
    }
  } else {
    if (!this->parent_->write_byte(ICM42670_REG_INT_SOURCE1, int_source)) {
      return false;
    }
  }

  // Configure interrupt output (INT_CONFIG register)
  // Bit 2: INT1_DRIVE_CIRCUIT (0=open drain, 1=push-pull)
  // Bit 1: INT1_POLARITY (0=active low, 1=active high)
  // Bit 0: INT1_MODE (0=pulse, 1=latch)
  uint8_t int_config;
  if (!this->parent_->read_byte(ICM42670_REG_INT_CONFIG, &int_config)) {
    return false;
  }
  int_config |= 0x06;  // Push-pull, active high for INT1
  if (this->interrupt_number_ == 2) {
    int_config |= 0x60;  // Same settings for INT2 (bits 5:4)
  }
  if (!this->parent_->write_byte(ICM42670_REG_INT_CONFIG, int_config)) {
    return false;
  }

  return true;
}

void ICM42670WoMBinarySensor::loop() {
  if (this->interrupt_triggered_) {
    this->interrupt_triggered_ = false;
    ESP_LOGV(TAG, "WoM: GPIO interrupt triggered");

    // Read INT_STATUS to check WoM event and clear interrupt
    uint8_t status;
    if (this->parent_->read_byte(ICM42670_REG_INT_STATUS, &status)) {
      // INT_STATUS: Bit 3 = WOM_Z_INT, Bit 2 = WOM_Y_INT, Bit 1 = WOM_X_INT
      bool wom_event = (status & 0x0E) != 0;
      if (wom_event) {
        ESP_LOGI(TAG, "WoM: Motion detected! (INT_STATUS=0x%02X)", status);
        this->publish_state(true);
        this->last_state_ = true;
        this->motion_detected_time_ = millis();
      }
    } else {
      ESP_LOGW(TAG, "WoM: Failed to read INT_STATUS");
    }
  }

  // Auto-clear motion state after hold time
  if (this->last_state_ && (millis() - this->motion_detected_time_ >= MOTION_HOLD_TIME_MS)) {
    ESP_LOGV(TAG, "WoM: Motion cleared (hold time elapsed)");
    this->publish_state(false);
    this->last_state_ = false;
  }
}

}  // namespace icm42670
}  // namespace esphome
