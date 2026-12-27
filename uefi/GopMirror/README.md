# Patriot GOP Mirror DXE driver (experimental)

This is separate from the Patriot 6.4 joint-GOP Supported()/Start() experiment.

## Behaviour
- Loads as a UEFI DXE driver from rEFInd's drivers_x64 directory.
- Uses the firmware console GOP as source and requires exactly one other GOP on the same PCI controller.
- Reads the live source image through GOP BLT, scales it with aspect ratio preserved, and writes it to the second GOP at 10 Hz.
- Adds black letterbox/pillarbox for displays with different aspect ratios.

## Hard limits
This driver does NOT initialize the AMD display engine, train DP/HDMI links, enable a connector, or replace AMD's hardware GOP. Both physical outputs must already be active and expose separate GOP handles. If only one GOP is visible, it exits with EFI_UNSUPPORTED and leaves the display untouched.

It never calls AMD DriverBinding.Start(), never changes GOP modes, and stops if either display mode changes or a BLT operation fails. Resolutions are bounded to 4096x4096 and 4096x2160 pixels total.

The hypothesis is new: continuously mirror the live menu image from one already-active GOP to the other, instead of asking AMD to create a combined GOP. This is not a production driver. It still needs an EDK II build, Secure Boot/MOK handling and physical testing on the RX 9070 XT, Denon and both displays. Full-frame BLT at 10 Hz may be slow or unsupported on a particular firmware.

## Safety
Do not flash the VBIOS or replace the active loader. Test from a separate Patriot USB copy and keep the known-good loader and Windows Boot Manager available.
