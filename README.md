# OpenWRT DPI Bypass Program

This Lua script provides a solution for bypassing Deep Packet Inspection (DPI) on OpenWRT routers.

## Features

- Manipulates iptables rules to fragment packets and avoid DPI detection
- Modifies packet headers to bypass filtering
- Includes DNS over HTTPS setup to bypass DNS blocking
- Provides easy start/stop/status commands

## Installation

1. Copy the `dpi_bypass` script to your OpenWRT router:
   ```bash
   scp dpi_bypass root@your_openwrt_router:/root/
   ```

2. Make the script executable:
   ```bash
   chmod +x /root/dpi_bypass
   ```

## Usage

Run the script with one of the following commands:

```bash
# Start DPI bypass
lua /root/dpi_bypass start

# Stop DPI bypass
lua /root/dpi_bypass stop

# Check current iptables rules
lua /root/dpi_bypass status

# Show help
lua /root/dpi_bypass help
```

## How It Works

The script implements several techniques to bypass DPI:

1. **Packet Fragmentation**: Uses iptables TCPMSS to clamp MSS to PMTU, fragmenting packets
2. **Flag Filtering**: Drops packets with specific TCP flags that might trigger DPI
3. **TTL Modification**: Changes TTL values to avoid detection
4. **TOS Setting**: Sets Type of Service for HTTPS traffic

## Important Notes

- This script requires root privileges to modify iptables
- Always test in a safe environment first
- Some techniques might affect network performance
- Make sure to comply with your local laws and regulations

## Disclaimer

This tool is provided for educational purposes only. Use responsibly and in accordance with your local laws. The author is not responsible for any misuse of this tool.