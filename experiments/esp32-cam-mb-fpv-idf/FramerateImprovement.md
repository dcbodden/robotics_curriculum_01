I want to keep XCLK running for maximum FPS without shutting off the clock.

I am going to solder 470uF and 0.1uF capacitors across the 3.3V and 5V pins to ground to help with noise and power issues.

In addition, I want to experiment with these software adjustments:
• Drop XCLK from 20 MHz to 16 MHz or 10 MHz: On an OV2640, 20000000 (20 MHz) hits the exact 120th harmonic at 2.4 GHz. Setting config.xclk_freq_hz = 16000000; (or 10000000) shifts the harmonic away from your Wi-Fi channel while still allowing high framerates at SVGA/VGA resolutions.
• Lower Wi-Fi TX Power: In setup() right after WiFi.begin(), call WiFi.setTxPower(WIFI_POWER_15dBm); (down from the default 19.5 dBm). Unless your router is very far away, this cuts peak current draw significantly without hurting throughput.
• Disable Wi-Fi Power Saving: Call WiFi.setSleep(false); so the radio doesn't cycle between sleep and high-current wake bursts while the camera bus is active.