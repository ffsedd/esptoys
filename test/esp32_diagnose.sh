#!/usr/bin/env bash

# ESP32 Serial Diagnostic Tool
#
# Usage:
#   ./esp32-diagnostic.sh
#   ./esp32-diagnostic.sh /dev/ttyUSB0
#
# The script is intentionally read-only except for:
#   - optional installation of picocom
#   - optional installation of esptool
#   - optional esptool communication test
#
# It does NOT change permissions or system settings.

set -u

PORT="${1:-}"

# ---------------------------------------------------------------------------
# Colors
# ---------------------------------------------------------------------------

if [[ -t 1 ]]; then
    RED='\033[0;31m'
    GREEN='\033[0;32m'
    YELLOW='\033[1;33m'
    BLUE='\033[0;34m'
    CYAN='\033[0;36m'
    BOLD='\033[1m'
    RESET='\033[0m'
else
    RED=''
    GREEN=''
    YELLOW=''
    BLUE=''
    CYAN=''
    BOLD=''
    RESET=''
fi

# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------

section() {
    echo
    echo -e "${BOLD}${BLUE}============================================================${RESET}"
    echo -e "${BOLD}${BLUE} $1${RESET}"
    echo -e "${BOLD}${BLUE}============================================================${RESET}"
}

info() {
    echo -e "${CYAN}[INFO]${RESET} $*"
}

ok() {
    echo -e "${GREEN}[ OK ]${RESET} $*"
}

warn() {
    echo -e "${YELLOW}[WARN]${RESET} $*"
}

fail() {
    echo -e "${RED}[FAIL]${RESET} $*"
}

run_cmd() {
    echo -e "${CYAN}\$ $*${RESET}"
    "$@"
}

command_exists() {
    command -v "$1" >/dev/null 2>&1
}

# ---------------------------------------------------------------------------
# Header
# ---------------------------------------------------------------------------

echo
echo -e "${BOLD}ESP32 Serial Connection Diagnostic${RESET}"
echo "Date:    $(date)"
echo "Host:    $(hostname)"
echo "Kernel:  $(uname -sr)"
echo "User:    ${USER:-unknown}"

if [[ -n "$PORT" ]]; then
    echo "Port:    $PORT"
else
    echo "Port:    auto-detect"
fi

# ---------------------------------------------------------------------------
# 1. USB devices
# ---------------------------------------------------------------------------

section "1. USB DEVICE DETECTION"

if command_exists lsusb; then

    USB_OUTPUT="$(lsusb 2>&1)"

    echo "$USB_OUTPUT"

    if echo "$USB_OUTPUT" | grep -Ei \
        'CP210|Silicon Labs|CH340|CH341|FTDI|QinHeng|Espressif|ESP32' \
        >/dev/null; then

        ok "Potential ESP32 USB/serial device detected."

    else

        warn "No obvious ESP32 USB-serial device found."
        warn "This does not necessarily mean the ESP32 is absent."

    fi

else

    warn "lsusb is not installed."
    warn "Install with: sudo apt install usbutils"

fi

# ---------------------------------------------------------------------------
# 2. Serial devices
# ---------------------------------------------------------------------------

section "2. SERIAL DEVICE DETECTION"

mapfile -t SERIAL_DEVICES < <(
    compgen -G "/dev/ttyUSB*" || true
    compgen -G "/dev/ttyACM*" || true
)

if [[ ${#SERIAL_DEVICES[@]} -eq 0 ]]; then

    fail "No /dev/ttyUSB* or /dev/ttyACM* devices found."

    echo
    echo "Possible causes:"
    echo "  - USB cable is charge-only"
    echo "  - ESP32 is not powered"
    echo "  - USB port/cable problem"
    echo "  - USB-serial driver problem"
    echo "  - ESP32 hardware problem"

else

    ok "Serial device(s) found:"
    printf '  %s\n' "${SERIAL_DEVICES[@]}"

fi

# Select port automatically if none was supplied
if [[ -z "$PORT" && ${#SERIAL_DEVICES[@]} -gt 0 ]]; then

    if [[ ${#SERIAL_DEVICES[@]} -eq 1 ]]; then

        PORT="${SERIAL_DEVICES[0]}"
        info "Automatically selected: $PORT"

    else

        warn "Multiple serial devices found."
        echo
        printf '  %s\n' "${SERIAL_DEVICES[@]}"
        echo
        warn "Run this script with the desired port explicitly:"
        echo "  $0 /dev/ttyUSB0"

    fi

fi

# ---------------------------------------------------------------------------
# 3. Device details
# ---------------------------------------------------------------------------

section "3. SERIAL DEVICE DETAILS"

if [[ -n "$PORT" && -e "$PORT" ]]; then

    echo "Device: $PORT"

    ls -l "$PORT"

    echo
    echo "File type:"

    stat "$PORT"

    echo
    echo "udev properties:"

    if command_exists udevadm; then

        udevadm info -q property -n "$PORT" 2>/dev/null |
            sort |
            grep -E \
            '^(DEVNAME|DEVPATH|ID_|MAJOR|MINOR|SUBSYSTEM|DRIVER|PRODUCT|TYPE)=' \
            || true

    else

        warn "udevadm not available."

    fi

else

    warn "Selected serial device does not exist: ${PORT:-<none>}"

fi

# ---------------------------------------------------------------------------
# 4. USB serial driver
# ---------------------------------------------------------------------------

section "4. USB SERIAL DRIVER"

if [[ -n "$PORT" && -e "$PORT" ]] && command_exists udevadm; then

    DRIVER="$(
        udevadm info -a -n "$PORT" 2>/dev/null |
        grep -m1 'DRIVER==' |
        sed -E 's/.*DRIVER=="([^"]+)".*/\1/'
    )"

    if [[ -n "$DRIVER" ]]; then

        ok "Detected driver: $DRIVER"

    else

        warn "Could not determine the USB serial driver."

    fi

    echo
    echo "Common ESP32 USB serial drivers:"
    echo "  CP210x  -> cp210x"
    echo "  CH340   -> ch341"
    echo "  FTDI    -> ftdi_sio"
    echo "  Native USB ESP32 -> often cdc_acm"

else

    warn "Cannot determine driver without a serial device."

fi

# ---------------------------------------------------------------------------
# 5. Kernel messages
# ---------------------------------------------------------------------------

section "5. KERNEL / USB MESSAGES"

info "Recent kernel messages related to USB and serial devices:"

if command_exists dmesg; then

    if dmesg >/dev/null 2>&1; then

        dmesg |
            grep -Ei \
            'usb|ttyUSB|ttyACM|cp210|ch34|ftdi|cdc_acm|serial' |
            tail -50 ||
            warn "No relevant kernel messages found."

    else

        warn "Cannot read dmesg without elevated privileges."

        echo
        echo "Try:"
        echo "  sudo dmesg | tail -50"

    fi

else

    warn "dmesg command not available."

fi

# ---------------------------------------------------------------------------
# 6. User permissions
# ---------------------------------------------------------------------------

section "6. USER PERMISSIONS"

echo "Current user:"
id

echo
echo "Groups:"
groups

echo

if groups | grep -qw dialout; then

    ok "User belongs to the 'dialout' group."

else

    warn "User does NOT belong to the 'dialout' group."
    warn "This can prevent access to /dev/ttyUSB* and /dev/ttyACM*."

    echo
    echo "Typical fix:"
    echo "  sudo usermod -aG dialout \$USER"
    echo "Then log out and log back in."

fi

if [[ -n "$PORT" && -e "$PORT" ]]; then

    echo
    echo "Port permissions:"
    ls -l "$PORT"

    if [[ -r "$PORT" && -w "$PORT" ]]; then

        ok "Current user has read/write access to $PORT."

    else

        fail "Current user does NOT have read/write access to $PORT."

    fi

fi

# ---------------------------------------------------------------------------
# 7. Processes using serial port
# ---------------------------------------------------------------------------

section "7. PROCESSES USING SERIAL PORT"

if [[ -n "$PORT" && -e "$PORT" ]]; then

    if command_exists lsof; then

        echo "lsof:"

        if lsof "$PORT" 2>/dev/null; then

            warn "A process currently has the serial port open."

        else

            ok "No process found using $PORT."

        fi

    else

        warn "lsof is not installed."

        echo "Install with:"
        echo "  sudo apt install lsof"

    fi

    echo

    if command_exists fuser; then

        echo "fuser:"
        fuser -v "$PORT" 2>&1 || true

    fi

else

    warn "Cannot check processes because no valid serial port was selected."

fi

# ---------------------------------------------------------------------------
# 8. ModemManager check
# ---------------------------------------------------------------------------

section "8. MODEMMANAGER"

if command_exists systemctl; then

    if systemctl is-active --quiet ModemManager 2>/dev/null; then

        warn "ModemManager is running."

        if [[ -n "$PORT" && -e "$PORT" ]]; then

            echo
            echo "ModemManager may temporarily open serial devices."
            echo "Check:"
            echo "  sudo journalctl -u ModemManager --since '5 minutes ago'"

        fi

    else

        ok "ModemManager is not active."

    fi

else

    warn "systemctl not available."

fi

# ---------------------------------------------------------------------------
# 9. Serial terminal tools
# ---------------------------------------------------------------------------

section "9. SERIAL TERMINAL TOOLS"

for tool in screen minicom picocom; do

    if command_exists "$tool"; then

        ok "$tool: $(command -v "$tool")"

    else

        echo "  $tool: not installed"

    fi

done

# picocom is the preferred serial monitor
if ! command_exists picocom; then

    echo
    warn "picocom is not installed."
    echo
    read -r -p "Install picocom now? [y/N] " INSTALL_PICOCOM

    if [[ "$INSTALL_PICOCOM" =~ ^[Yy]$ ]]; then

        if command_exists apt; then

            echo
            info "Installing picocom..."

            if sudo apt update && sudo apt install -y picocom; then

                if command_exists picocom; then

                    ok "picocom installed successfully."

                else

                    fail "picocom installation completed but picocom was not found."

                fi

            else

                fail "picocom installation failed."

            fi

        else

            warn "apt is not available."
            echo "Install picocom manually."

        fi

    else

        info "Skipping picocom installation."

    fi

fi

# ---------------------------------------------------------------------------
# 10. Python
# ---------------------------------------------------------------------------

section "10. PYTHON"

if command_exists python3; then

    ok "Python: $(python3 --version 2>&1)"
    echo "Path: $(command -v python3)"

else

    warn "python3 not found."

fi

# ---------------------------------------------------------------------------
# 11. esptool
# ---------------------------------------------------------------------------

section "11. ESPTOOL"

ESPTOOL_FOUND=0

# Check standalone esptool executable first
if command_exists esptool; then

    ESPTOOL_FOUND=1

    ok "esptool found:"
    echo "Path: $(command -v esptool)"

    esptool version 2>&1 || true

# Check Python module
elif command_exists python3 &&
    python3 -m esptool version >/dev/null 2>&1; then

    ESPTOOL_FOUND=1

    ok "Python esptool module found."

    python3 -m esptool version 2>&1 || true

else

    warn "esptool is not installed."

    echo
    echo "Recommended installation:"
    echo "  python3 -m pip install --user esptool"
    echo

    read -r -p "Install esptool now? [y/N] " INSTALL_ESPTOOL

    if [[ "$INSTALL_ESPTOOL" =~ ^[Yy]$ ]]; then

        if ! command_exists python3; then

            fail "python3 is not installed."

            echo
            echo "Install with:"
            echo "  sudo apt install python3"

        elif python3 -m pip --version >/dev/null 2>&1; then

            echo
            info "Installing esptool..."

            if python3 -m pip install --user esptool; then

                # User-local Python executables are normally installed here.
                export PATH="$HOME/.local/bin:$PATH"

                if command_exists esptool; then

                    ESPTOOL_FOUND=1

                    ok "esptool installed successfully."
                    echo "Path: $(command -v esptool)"
                    esptool version 2>&1 || true

                elif python3 -m esptool version >/dev/null 2>&1; then

                    ESPTOOL_FOUND=1

                    ok "esptool Python module installed."
                    python3 -m esptool version 2>&1 || true

                else

                    fail "esptool installation completed but it could not be found."

                    echo
                    echo "Try:"
                    echo "  export PATH=\"\$HOME/.local/bin:\$PATH\""

                fi

            else

                fail "esptool installation failed."

            fi

        else

            warn "Python pip is not installed."

            echo
            echo "Install pip with:"
            echo "  sudo apt install python3-pip"

            echo
            read -r -p "Install python3-pip now? [y/N] " INSTALL_PIP

            if [[ "$INSTALL_PIP" =~ ^[Yy]$ ]]; then

                if command_exists apt; then

                    if sudo apt update && sudo apt install -y python3-pip; then

                        ok "python3-pip installed."

                        echo
                        info "Installing esptool..."

                        if python3 -m pip install --user esptool; then

                            export PATH="$HOME/.local/bin:$PATH"

                            if command_exists esptool; then

                                ESPTOOL_FOUND=1

                                ok "esptool installed successfully."
                                echo "Path: $(command -v esptool)"
                                esptool version 2>&1 || true

                            elif python3 -m esptool version >/dev/null 2>&1; then

                                ESPTOOL_FOUND=1

                                ok "esptool Python module installed."
                                python3 -m esptool version 2>&1 || true

                            else

                                fail "esptool was installed but could not be located."

                            fi

                        else

                            fail "esptool installation failed."

                        fi

                    else

                        fail "Could not install python3-pip."

                    fi

                else

                    warn "apt is not available."
                    echo "Install python3-pip manually."

                fi

            else

                info "Skipping python3-pip/esptool installation."

            fi

        fi

    else

        info "Skipping esptool installation."

    fi

fi

# ---------------------------------------------------------------------------
# 12. ESP32 communication test
# ---------------------------------------------------------------------------

section "12. ESP32 CHIP COMMUNICATION"

if [[ -z "$PORT" ]]; then

    warn "No serial port selected."

    echo
    echo "Run:"
    echo "  $0 /dev/ttyUSB0"

    echo
    echo "or:"
    echo "  $0 /dev/ttyACM0"

elif [[ ! -e "$PORT" ]]; then

    fail "Serial port does not exist: $PORT"

elif [[ "$ESPTOOL_FOUND" -eq 0 ]]; then

    warn "esptool unavailable."
    echo "Install it and rerun the diagnostic."

else

    echo
    info "Attempting to communicate with ESP32:"
    echo
    echo "  Port: $PORT"
    echo "  Baud: 115200"
    echo

    if command_exists esptool; then

        esptool \
            --port "$PORT" \
            --baud 115200 \
            chip-id

        ESPTOOL_STATUS=$?

    else

        python3 -m esptool \
            --port "$PORT" \
            --baud 115200 \
            chip-id

        ESPTOOL_STATUS=$?

    fi

    echo

    if [[ "$ESPTOOL_STATUS" -eq 0 ]]; then

        ok "ESP32 communication successful."

    else

        fail "esptool could not communicate with the ESP32."

        echo
        echo "Try manual bootloader mode:"
        echo
        echo "  1. Hold the BOOT button."
        echo "  2. Press and release EN/RESET."
        echo "  3. Release BOOT."
        echo "  4. Run this test again:"
        echo
        echo "     $0 $PORT"

    fi

fi

# ---------------------------------------------------------------------------
# 13. Final summary
# ---------------------------------------------------------------------------

section "13. DIAGNOSTIC SUMMARY"

echo

if [[ ${#SERIAL_DEVICES[@]} -eq 0 ]]; then

    fail "No serial device detected."

    echo
    echo "FIRST THINGS TO CHECK:"
    echo "  1. USB cable supports DATA."
    echo "  2. ESP32 is powered."
    echo "  3. Try another USB port."
    echo "  4. Try another USB cable."
    echo "  5. Check: sudo dmesg -w"

else

    ok "Serial device detected."

    if [[ -n "$PORT" && -e "$PORT" ]]; then

        if [[ -r "$PORT" && -w "$PORT" ]]; then

            ok "Serial device is accessible."

        else

            fail "Serial device permissions are insufficient."

        fi

        if command_exists lsof &&
            lsof "$PORT" >/dev/null 2>&1; then

            warn "Another process is using the serial port."

        else

            ok "Serial port is not obviously occupied."

        fi

    fi

fi

# ---------------------------------------------------------------------------
# Optional serial monitor
# ---------------------------------------------------------------------------

echo
echo -e "${BOLD}Recommended next step:${RESET}"

if [[ ${#SERIAL_DEVICES[@]} -eq 0 ]]; then

    echo "  Run:"
    echo "    sudo dmesg -w"
    echo
    echo "  Then unplug and reconnect the ESP32."

elif [[ -n "$PORT" && -e "$PORT" ]]; then

    echo "  Serial port: $PORT"
    echo
    echo "  Press the ESP32 RESET/EN button to see boot messages."
    echo

    if command_exists picocom; then

        read -r -p "Start picocom at 115200 baud now? [Y/n] " RUN_PICOCOM

        if [[ ! "$RUN_PICOCOM" =~ ^[Nn]$ ]]; then

            echo
            info "Starting picocom..."
            echo "Exit with: Ctrl-A Ctrl-X"
            echo

            sleep 1

            picocom -b 115200 --imap lfcrlf "$PORT"

        else

            echo
            echo "Run manually:"
            echo "  picocom -b 115200 $PORT"

        fi

    else

        warn "picocom is not installed."

        echo
        echo "Install with:"
        echo "  sudo apt install picocom"

        echo
        echo "Then run:"
        echo "  picocom -b 115200 $PORT"

    fi

    echo
    echo "If necessary, test bootloader mode:"
    echo "  python3 -m esptool --port \"$PORT\" chip-id"

else

    echo "  Specify the port explicitly, for example:"
    echo "    $0 /dev/ttyUSB0"

fi

echo
echo -e "${BOLD}Diagnostic complete.${RESET}"
echo
