# How to Build the Installer (v1.2)

To generate a Windows Installer (`.exe`) that can be uninstalled via Control Panel, you need **Inno Setup**.

## Prerequisites
1.  **Download & Install Inno Setup**:
    -   Official Site: [https://jrsoftware.org/isdl.php](https://jrsoftware.org/isdl.php)
    -   Install the latest version (Unicode).

## Build Steps
1.  Open the project folder.
2.  Right-click on `setup.iss`.
3.  Select **"Compile"** (if Inno Setup is installed).
    -   OR open Inno Setup Compiler, open `setup.iss`, and click **Build > Compile**.

## Output
-   The installer will be generated in the `installer/` folder.
-   File name: `HTKIS_DHCP_DNS_Server_Setup_v1.2.exe`

## Note
The current environment does not have Inno Setup installed, so only the **Portable Version** (`Release_v1.2.zip`) is available immediately.
