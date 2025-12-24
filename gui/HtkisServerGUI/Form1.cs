using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Windows.Forms;
using System.Reflection;

namespace HtkisServerGUI;

public partial class Form1 : Form
{
    // Process Management
    private Process serverProcess;
    private bool isRunning = false;

    // UI Controls - Dashboard
    private ComboBox cmbInterfaces;
    private Button btnStartStop;
    private TextBox txtLog;
    private Label lblStatus;
    private PictureBox picStatus; // Simple colored box for status

    // UI Controls - DHCP
    private TextBox txtPoolStart;
    private TextBox txtPoolEnd;
    private TextBox txtSubnet;
    private TextBox txtGateway;
    private TextBox txtDNS;
    private TextBox txtLease;
    private Button btnSaveDHCP;

    // UI Controls - DNS
    private DataGridView dgvDNS;
    private Button btnSaveDNS;
    private Button btnReloadDNS;

    // System Tray
    private NotifyIcon trayIcon;
    private ContextMenuStrip trayMenu;

    public Form1()
    {
        InitializeComponent();
        ExtractEmbeddedResources(); // Extract dependencies on startup
        SetupProfessionalUI();
        LoadInterfaces();
        LoadDHCPConfig();
        LoadDNSRecords();
    }

    private void ExtractEmbeddedResources()
    {
        try
        {
            string[] resources = { "htkis_server.exe", "dhcp_config.txt", "dns_records.txt" };
            var assembly = Assembly.GetExecutingAssembly();
            // Use LocalApplicationData to avoid permission issues in Program Files
            string appDir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "HtkisServerManager");
            if (!Directory.Exists(appDir)) Directory.CreateDirectory(appDir);

            foreach (string resource in resources)
            {
                string resourceName = "HtkisServerGUI." + resource;
                string targetPath = Path.Combine(appDir, resource);

                // Only extract exe if missing, but config files should be extracted if missing
                // If you want to force update exe on new version, you can check version or always overwrite exe
                if (!File.Exists(targetPath) || resource.EndsWith(".exe")) 
                {
                    using (Stream stream = assembly.GetManifestResourceStream(resourceName))
                    {
                        if (stream != null)
                        {
                            using (FileStream fileStream = new FileStream(targetPath, FileMode.Create, FileAccess.Write))
                            {
                                stream.CopyTo(fileStream);
                            }
                        }
                    }
                }
            }
        }
        catch (Exception ex)
        {
            MessageBox.Show("Failed to extract embedded resources: " + ex.Message, "Error", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }

    private void SetupProfessionalUI()
    {
        try
        {
            using (var stream = Assembly.GetExecutingAssembly().GetManifestResourceStream("HtkisServerGUI.app1.ico"))
            {
                if (stream != null)
                {
                    this.Icon = new Icon(stream);
                }
            }
        }
        catch { /* Ignore icon load failure */ }

        this.Text = "HTKIS DHCP & DNS Server Manager v1.3 (Codename 011)";
        this.Size = new Size(800, 600);
        this.FormBorderStyle = FormBorderStyle.FixedSingle;
        this.MaximizeBox = true; // Allow minimize
        this.StartPosition = FormStartPosition.CenterScreen;
        
        // System Tray Init
        trayMenu = new ContextMenuStrip();
        trayMenu.Items.Add("Open", null, (s, e) => RestoreFromTray());
        trayMenu.Items.Add("Exit", null, (s, e) => ExitApplication());

        trayIcon = new NotifyIcon();
        trayIcon.Text = "HTKIS Server Manager";
        trayIcon.Icon = this.Icon;
        trayIcon.ContextMenuStrip = trayMenu;
        trayIcon.Visible = false;
        trayIcon.DoubleClick += (s, e) => RestoreFromTray();

        this.Resize += Form1_Resize;
        TabControl tabControl = new TabControl();
        tabControl.Dock = DockStyle.Fill;
        
        // === Tab 1: Dashboard ===
        TabPage tabDashboard = new TabPage("Dashboard");
        SetupDashboardTab(tabDashboard);
        tabControl.TabPages.Add(tabDashboard);

        // === Tab 2: DHCP Configuration ===
        TabPage tabDHCP = new TabPage("DHCP Settings");
        SetupDHCPTab(tabDHCP);
        tabControl.TabPages.Add(tabDHCP);

        // === Tab 3: DNS Management ===
        TabPage tabDNS = new TabPage("DNS Records");
        SetupDNSTab(tabDNS);
        tabControl.TabPages.Add(tabDNS);

        this.Controls.Add(tabControl);
        this.FormClosing += Form1_FormClosing;
    }

    private void SetupDashboardTab(TabPage tab)
    {
        tab.Padding = new Padding(10);
        tab.BackColor = Color.WhiteSmoke;

        // Group: Service Control
        GroupBox grpService = new GroupBox();
        grpService.Text = "Service Control";
        grpService.Location = new Point(10, 10);
        grpService.Size = new Size(745, 100);

        Label lblNic = new Label { Text = "Network Interface:", Location = new Point(20, 30), AutoSize = true };
        cmbInterfaces = new ComboBox { Location = new Point(130, 27), Width = 300, DropDownStyle = ComboBoxStyle.DropDownList };
        
        btnStartStop = new Button { Text = "Start Service", Location = new Point(450, 26), Width = 120, Height = 30, BackColor = Color.LightGray };
        btnStartStop.Click += BtnStartStop_Click;

        lblStatus = new Label { Text = "Status: Stopped", Location = new Point(590, 32), AutoSize = true, Font = new Font(this.Font, FontStyle.Bold) };
        picStatus = new PictureBox { Location = new Point(700, 30), Size = new Size(20, 20), BackColor = Color.Red, BorderStyle = BorderStyle.FixedSingle };

        grpService.Controls.Add(lblNic);
        grpService.Controls.Add(cmbInterfaces);
        grpService.Controls.Add(btnStartStop);
        grpService.Controls.Add(lblStatus);
        grpService.Controls.Add(picStatus);

        // Group: Live Logs
        GroupBox grpLogs = new GroupBox();
        grpLogs.Text = "Live Server Logs";
        grpLogs.Location = new Point(10, 120);
        grpLogs.Size = new Size(745, 400);

        txtLog = new TextBox();
        txtLog.Dock = DockStyle.Fill;
        txtLog.Multiline = true;
        txtLog.ReadOnly = true;
        txtLog.ScrollBars = ScrollBars.Vertical;
        txtLog.BackColor = Color.Black;
        txtLog.ForeColor = Color.Lime;
        txtLog.Font = new Font("Consolas", 9);

        grpLogs.Controls.Add(txtLog);

        tab.Controls.Add(grpService);
        tab.Controls.Add(grpLogs);
    }

    private void SetupDHCPTab(TabPage tab)
    {
        tab.BackColor = Color.White;
        
        GroupBox grpPool = new GroupBox { Text = "IP Pool Configuration", Location = new Point(20, 20), Size = new Size(350, 150) };
        
        grpPool.Controls.Add(new Label { Text = "Start IP:", Location = new Point(20, 30), AutoSize = true });
        txtPoolStart = new TextBox { Location = new Point(100, 27), Width = 200 };
        grpPool.Controls.Add(txtPoolStart);

        grpPool.Controls.Add(new Label { Text = "End IP:", Location = new Point(20, 60), AutoSize = true });
        txtPoolEnd = new TextBox { Location = new Point(100, 57), Width = 200 };
        grpPool.Controls.Add(txtPoolEnd);

        grpPool.Controls.Add(new Label { Text = "Subnet:", Location = new Point(20, 90), AutoSize = true });
        txtSubnet = new TextBox { Location = new Point(100, 87), Width = 200 };
        grpPool.Controls.Add(txtSubnet);

        GroupBox grpOptions = new GroupBox { Text = "Network Options", Location = new Point(390, 20), Size = new Size(350, 150) };

        grpOptions.Controls.Add(new Label { Text = "Gateway:", Location = new Point(20, 30), AutoSize = true });
        txtGateway = new TextBox { Location = new Point(100, 27), Width = 200 };
        grpOptions.Controls.Add(txtGateway);

        grpOptions.Controls.Add(new Label { Text = "DNS Server:", Location = new Point(20, 60), AutoSize = true });
        txtDNS = new TextBox { Location = new Point(130, 57), Width = 180 };
        grpOptions.Controls.Add(txtDNS);

        grpOptions.Controls.Add(new Label { Text = "Lease (sec):", Location = new Point(20, 90), AutoSize = true });
        txtLease = new TextBox { Location = new Point(130, 87), Width = 180 };
        grpOptions.Controls.Add(txtLease);

        btnSaveDHCP = new Button { Text = "Save Configuration", Location = new Point(20, 200), Size = new Size(150, 40) };
        btnSaveDHCP.Click += (s, e) => SaveDHCPConfig();

        tab.Controls.Add(grpPool);
        tab.Controls.Add(grpOptions);
        tab.Controls.Add(btnSaveDHCP);
    }

    private void SetupDNSTab(TabPage tab)
    {
        tab.BackColor = Color.White;
        
        dgvDNS = new DataGridView();
        dgvDNS.Location = new Point(20, 20);
        dgvDNS.Size = new Size(720, 400);
        dgvDNS.ColumnCount = 3;
        dgvDNS.Columns[0].Name = "Domain";
        dgvDNS.Columns[0].Width = 300;
        dgvDNS.Columns[1].Name = "IP Address";
        dgvDNS.Columns[1].Width = 200;
        dgvDNS.Columns[2].Name = "Status"; // Placeholder for future active/inactive
        dgvDNS.Columns[2].Width = 100;
        dgvDNS.AllowUserToAddRows = true;
        
        btnSaveDNS = new Button { Text = "Save Records", Location = new Point(20, 440), Size = new Size(150, 40) };
        btnSaveDNS.Click += (s, e) => SaveDNSRecords();

        btnReloadDNS = new Button { Text = "Reload from File", Location = new Point(190, 440), Size = new Size(150, 40) };
        btnReloadDNS.Click += (s, e) => LoadDNSRecords();

        tab.Controls.Add(dgvDNS);
        tab.Controls.Add(btnSaveDNS);
        tab.Controls.Add(btnReloadDNS);
    }

    // === Logic ===

    private void LoadInterfaces()
    {
        cmbInterfaces.Items.Clear();
        foreach (NetworkInterface ni in NetworkInterface.GetAllNetworkInterfaces())
        {
            if (ni.NetworkInterfaceType == NetworkInterfaceType.Wireless80211 || ni.NetworkInterfaceType == NetworkInterfaceType.Ethernet)
            {
                foreach (UnicastIPAddressInformation ip in ni.GetIPProperties().UnicastAddresses)
                {
                    if (ip.Address.AddressFamily == AddressFamily.InterNetwork)
                    {
                        cmbInterfaces.Items.Add($"{ni.Name} - {ip.Address}");
                    }
                }
            }
        }
        if (cmbInterfaces.Items.Count > 0) cmbInterfaces.SelectedIndex = 0;
    }

    private string GetConfigPath(string filename)
    {
        string exePath = FindServerExecutable();
        if (string.IsNullOrEmpty(exePath)) return filename; // Fallback
        return Path.Combine(Path.GetDirectoryName(exePath), filename);
    }

    private void LoadDHCPConfig()
    {
        string path = GetConfigPath("dhcp_config.txt");
        if (!File.Exists(path)) return;

        foreach (var line in File.ReadAllLines(path))
        {
            var parts = line.Split('=');
            if (parts.Length != 2) continue;
            string key = parts[0].Trim();
            string val = parts[1].Trim();

            if (key == "pool_start") txtPoolStart.Text = val;
            else if (key == "pool_end") txtPoolEnd.Text = val;
            else if (key == "subnet") txtSubnet.Text = val;
            else if (key == "gateway") txtGateway.Text = val;
            else if (key == "dns") txtDNS.Text = val;
            else if (key == "lease") txtLease.Text = val;
        }
    }

    private void SaveDHCPConfig()
    {
        string path = GetConfigPath("dhcp_config.txt");
        List<string> lines = new List<string>();
        lines.Add($"pool_start={txtPoolStart.Text}");
        lines.Add($"pool_end={txtPoolEnd.Text}");
        lines.Add($"subnet={txtSubnet.Text}");
        lines.Add($"gateway={txtGateway.Text}");
        lines.Add($"dns={txtDNS.Text}");
        lines.Add($"lease={txtLease.Text}");
        
        try {
            File.WriteAllLines(path, lines);
            MessageBox.Show("DHCP Configuration Saved. Restart server to apply.");
        } catch (Exception ex) {
            MessageBox.Show("Error saving DHCP config: " + ex.Message);
        }
    }

    private void LoadDNSRecords()
    {
        dgvDNS.Rows.Clear();
        string path = GetConfigPath("dns_records.txt");
        if (!File.Exists(path)) return;

        foreach (var line in File.ReadAllLines(path))
        {
            var parts = line.Split('=');
            if (parts.Length == 2)
            {
                dgvDNS.Rows.Add(parts[0].Trim(), parts[1].Trim(), "Active");
            }
        }
    }

    private void SaveDNSRecords()
    {
        string path = GetConfigPath("dns_records.txt");
        List<string> lines = new List<string>();
        
        foreach (DataGridViewRow row in dgvDNS.Rows)
        {
            if (row.IsNewRow) continue;
            if (row.Cells[0].Value == null || row.Cells[1].Value == null) continue;
            
            string domain = row.Cells[0].Value.ToString();
            string ip = row.Cells[1].Value.ToString();
            lines.Add($"{domain}={ip}");
        }

        try {
            File.WriteAllLines(path, lines);
            MessageBox.Show("DNS Records Saved. Restart server to apply.");
        } catch (Exception ex) {
            MessageBox.Show("Error saving DNS records: " + ex.Message);
        }
    }

    private void BtnStartStop_Click(object sender, EventArgs e)
    {
        if (isRunning) StopServer();
        else StartServer();
    }

    private void StartServer()
    {
        if (cmbInterfaces.SelectedItem == null) {
            MessageBox.Show("Please select a network interface.");
            return;
        }

        string selected = cmbInterfaces.SelectedItem.ToString();
        string ip = selected.Split('-').Last().Trim();
        string exePath = FindServerExecutable();

        if (string.IsNullOrEmpty(exePath)) {
            string debugInfo = "Searched in parent directories of:\n" + AppDomain.CurrentDomain.BaseDirectory;
            MessageBox.Show("Could not find htkis_server.exe.\n\n" + debugInfo);
            return;
        }

        ProcessStartInfo psi = new ProcessStartInfo();
        psi.FileName = exePath;
        psi.Arguments = ip;
        psi.UseShellExecute = false;
        psi.RedirectStandardOutput = true;
        psi.RedirectStandardError = true;
        psi.CreateNoWindow = true;
        psi.WorkingDirectory = Path.GetDirectoryName(exePath);

        serverProcess = new Process();
        serverProcess.StartInfo = psi;
        serverProcess.OutputDataReceived += (s, e) => AppendLog(e.Data);
        serverProcess.ErrorDataReceived += (s, e) => AppendLog(e.Data);

        try {
            serverProcess.Start();
            serverProcess.BeginOutputReadLine();
            serverProcess.BeginErrorReadLine();
            isRunning = true;
            
            btnStartStop.Text = "Stop Service";
            btnStartStop.BackColor = Color.Salmon;
            lblStatus.Text = "Status: Running";
            lblStatus.ForeColor = Color.Green;
            picStatus.BackColor = Color.Lime;
            cmbInterfaces.Enabled = false;
            
            AppendLog($"Service started on {ip}");
        } catch (Exception ex) {
            MessageBox.Show($"Failed to start server: {ex.Message}");
        }
    }

    private void StopServer()
    {
        if (serverProcess != null && !serverProcess.HasExited) {
            try {
                serverProcess.Kill();
                serverProcess.WaitForExit();
            } catch { }
        }
        isRunning = false;
        
        btnStartStop.Text = "Start Service";
        btnStartStop.BackColor = Color.LightGray;
        lblStatus.Text = "Status: Stopped";
        lblStatus.ForeColor = Color.Black;
        picStatus.BackColor = Color.Red;
        cmbInterfaces.Enabled = true;
        
        AppendLog("Service stopped.");
    }

    private void AppendLog(string text)
    {
        if (string.IsNullOrEmpty(text)) return;
        if (txtLog.InvokeRequired) {
            txtLog.Invoke(new Action<string>(AppendLog), text);
        } else {
            text = System.Text.RegularExpressions.Regex.Replace(text, @"\x1B\[[^@-~]*[@-~]", "");
            txtLog.AppendText(text + Environment.NewLine);
        }
    }

    private string FindServerExecutable()
    {
        // Check AppData first (Deployed location)
        string appDataPath = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "HtkisServerManager", "htkis_server.exe");
        if (File.Exists(appDataPath)) return appDataPath;

        string current = AppDomain.CurrentDomain.BaseDirectory;
        // Try searching up to 10 levels
        for (int i = 0; i < 10; i++)
        {
            string path = Path.Combine(current, "htkis_server.exe");
            if (File.Exists(path)) return path;
            
            path = Path.Combine(current, "bin", "htkis_server.exe");
            if (File.Exists(path)) return path;

            // Check for htkis-DHCPandDNS-server1.0 specific structure
            path = Path.Combine(current, "htkis-DHCPandDNS-server1.0", "bin", "htkis_server.exe");
            if (File.Exists(path)) return path;

            DirectoryInfo parent = Directory.GetParent(current);
            if (parent == null) break;
            current = parent.FullName;
        }
        return null;
    }

    private void Form1_Resize(object sender, EventArgs e)
    {
        if (this.WindowState == FormWindowState.Minimized)
        {
            this.Hide();
            trayIcon.Visible = true;
            trayIcon.ShowBalloonTip(1000, "HTKIS Server Manager", "Running in background.", ToolTipIcon.Info);
        }
    }

    private void RestoreFromTray()
    {
        this.Show();
        this.WindowState = FormWindowState.Normal;
        trayIcon.Visible = false;
        this.Activate(); // Bring to front
    }

    private void ExitApplication()
    {
        StopServer();
        trayIcon.Visible = false;
        Application.Exit();
    }

    private void Form1_FormClosing(object sender, FormClosingEventArgs e)
    {
        if (e.CloseReason == CloseReason.UserClosing)
        {
            // Optional: If user clicks X, ask or minimize? 
            // For now, let's keep X as Exit, and Minimize (-) as Minimize to Tray
            // But if you want X to minimize too, uncomment below:
            /*
            e.Cancel = true;
            this.WindowState = FormWindowState.Minimized;
            */
        }
        StopServer();
    }
}
