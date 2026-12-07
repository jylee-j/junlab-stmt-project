# junlab-stmt-project
JUNLAB'S PROJECT 02
# ⏱️ ESP32 DIY Stackmat Timer

A DIY Stackmat timer for speedcubing and sport stacking built with an **ESP32** (using its built-in capacitive touch sensors) and a **1602 I2C LCD**.

> **[🇰🇷 한국어 설명서 (Korean README)](./README_KR.md)**
## ✨ Features
* **Capacitive Touch Pads**: Uses ESP32's native touch pins—no external touch sensor modules required (works with copper tape or aluminum foil).
* **Millisecond Precision**: Displays elapsed time in `MM:SS.mmm` (`00:00.000`) format.
* **Intuitive LED Indicators**:
  * 🔴 **Red LED**: Both hands on pads (`0.55s` hold check)
  * 🟢 **Green LED**: Ready to start (`READY!`)
  * 🟡 **Red + Green LED**: Timer stopped (`FINISH!`)
* **Physical Reset Button**: Resets the timer back to the idle state (`STACKMAT READY`).
* **Noise Reduction**: Optimized I2C clock speed (`50kHz`) and multi-sample averaging to prevent LCD character corruption from static noise.

---

## 🛠️ Hardware Requirements (BOM)
* **MCU**: ESP32 Development Board
* **Display**: 1602 Character LCD with I2C Interface Module
* **Touch Pads**: 2x Copper tape or aluminum foil pads (covering with clear tape/vinyl is recommended for insulation)
* **LEDs**: 1x Red LED, 1x Green LED
* **Resistors**: 2x 220Ω – 330Ω resistors (for LEDs)
* **Button**: 1x Tactile push button
* **Misc**: Breadboard and jumper wires

---

## 🔌 Pinout & Wiring

### 1. 1602 I2C LCD

| LCD Pin | ESP32 Pin | Notes |
| :--- | :--- | :--- |
| **GND** | `GND` | Ground |
| **VCC** | `5V (VIN)` | 5V power required for proper contrast |
| **SDA** | `GPIO 21` | I2C Data |
| **SCL** | `GPIO 22` | I2C Clock |

### 2. Capacitive Touch Pads

| Component | ESP32 Pin | Connection |
| :--- | :--- | :--- |
| **Left Hand Pad** | `GPIO 32` (T9) | Direct wire connection to pad |
| **Right Hand Pad** | `GPIO 33` (T8) | Direct wire connection to pad |

> **💡 Tip:** Direct skin contact with bare metal pads can introduce static noise and scramble the LCD characters. Cover the pads with a thin layer of **clear tape or vinyl** for clean, reliable readings.

### 3. Reset Button & Status LEDs

| Component | Positive / Signal | Negative / GND | Notes |
| :--- | :--- | :--- | :--- |
| **Reset Button** | `GPIO 25` | `GND` | Uses internal pull-up (`INPUT_PULLUP`) |
| **Red LED** | `GPIO 26` → `220Ω Resistor` | `GND` | Indicates holding state |
| **Green LED** | `GPIO 27` → `220Ω Resistor` | `GND` | Indicates ready state |

---

## ⚙️ Setup & Configuration

1. **Install Required Library**
   * Open Arduino IDE Library Manager and install **`LiquidCrystal I2C`** (by Frank de Brabander).
2. **Check LCD I2C Address**
   * If nothing appears on the screen, change `0x27` to `0x3F` in the code:
   ```cpp
   LiquidCrystal_I2C lcd(0x27, 16, 2);
   ```
3. **Calibrate Touch Sensitivity (`TOUCH_THRESHOLD`)**
   * Touch values vary depending on pad size and insulation thickness. Open the Serial Monitor (`115200 baud`) in the `IDLE` state to check raw values and adjust the threshold:
   ```cpp
   // Triggers touch when reading drops at or below this value (Default: 180)
   const int TOUCH_THRESHOLD = 180;
   ```
   * **More sensitive**: Increase the value (e.g., `180` → `195`)
   * **Less sensitive** (prevent false triggers): Decrease the value (e.g., `180` → `160`)

---

## 🎮 How It Works (State Machine)
1. **IDLE (`STACKMAT READY`)**: Waiting state (`00:00.000`).
2. **HOLDING (`HOLD...`)**: Place both hands on the pads; Red LED turns on (`0.55s` hold required).
3. **READY (`READY!`)**: After `0.55s`, Green LED turns on. Ready to start.
4. **RUNNING (`SOLVING...`)**: Release both hands to start the timer.
5. **STOPPED (`FINISH!`)**: Touch both pads simultaneously to stop the timer. Press the Reset button or hold both hands again to start a new solve.
