using System.Diagnostics;
using System.Text.RegularExpressions;

namespace KernClient;

internal static class Program
{
    [STAThread]
    static void Main()
    {
        ApplicationConfiguration.Initialize();
        Application.Run(new KernForm());
    }
}

sealed class KernForm : Form
{
    readonly Label status = new() { AutoSize = true, ForeColor = Color.Gainsboro, Font = new Font("Segoe UI", 9) };
    readonly TextBox pathBox = new() { ReadOnly = true, Width = 470, BackColor = Color.FromArgb(25, 27, 30), ForeColor = Color.Gainsboro, BorderStyle = BorderStyle.FixedSingle };
    string? gameRoot;

    public KernForm()
    {
        Text = "KERN Client";
        MinimumSize = new Size(720, 470);
        Size = new Size(820, 540);
        StartPosition = FormStartPosition.CenterScreen;
        BackColor = Color.FromArgb(17, 19, 22);
        ForeColor = Color.White;
        Font = new Font("Segoe UI", 10);
        var title = new Label { Text = "K E R N", Font = new Font("Segoe UI Semibold", 30), ForeColor = Color.White, AutoSize = true, Location = new Point(34, 24) };
        var sub = new Label { Text = "COUNTER-STRIKE 1.6 CLIENT", ForeColor = Color.Silver, Font = new Font("Segoe UI", 9), AutoSize = true, Location = new Point(40, 78) };
        var line = new Panel { BackColor = Color.FromArgb(80, 85, 92), Location = new Point(36, 118), Size = new Size(730, 1) };
        var gameLabel = new Label { Text = "УСТАНОВКА COUNTER-STRIKE", AutoSize = true, ForeColor = Color.Silver, Location = new Point(40, 148) };
        pathBox.Location = new Point(40, 180);
        var detect = MakeButton("НАЙТИ STEAM CS 1.6", 530, 177, 235, 38);
        detect.Click += (_, _) => Detect();
        var install = MakeButton("УСТАНОВИТЬ KERN", 40, 245, 220, 48);
        install.Click += (_, _) => Install();
        var launch = MakeButton("ЗАПУСТИТЬ ИГРУ", 275, 245, 220, 48);
        launch.BackColor = Color.FromArgb(205, 210, 216);
        launch.ForeColor = Color.FromArgb(18, 20, 23);
        launch.Click += (_, _) => Launch();
        var restore = MakeButton("ВОССТАНОВИТЬ ORIGINAL", 510, 245, 255, 48);
        restore.Click += (_, _) => Restore();
        var note = new Label { Text = "Требуется установленная Steam-версия Counter-Strike 1.6.\r\nДля тестирования изменённого клиента используется режим -insecure.", AutoSize = true, ForeColor = Color.Gray, Location = new Point(40, 330) };
        status.Location = new Point(40, 405);
        status.Text = "Ожидание. Найди установленную игру.";
        Controls.AddRange([title, sub, line, gameLabel, pathBox, detect, install, launch, restore, note, status]);
        Detect();
    }

    Button MakeButton(string text, int x, int y, int w, int h)
    {
        var b = new Button { Text = text, Location = new Point(x, y), Size = new Size(w, h), FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(39, 43, 48), ForeColor = Color.White, Font = new Font("Segoe UI Semibold", 9), Cursor = Cursors.Hand };
        b.FlatAppearance.BorderColor = Color.FromArgb(100, 106, 114);
        b.FlatAppearance.MouseOverBackColor = Color.FromArgb(58, 63, 70);
        Controls.Add(b);
        return b;
    }

    void SetStatus(string s) => status.Text = s;

    void Detect()
    {
        gameRoot = FindGame();
        if (gameRoot is null) { pathBox.Text = ""; SetStatus("Steam CS 1.6 не найдена. Проверь установку Steam."); return; }
        pathBox.Text = gameRoot;
        SetStatus(File.Exists(Path.Combine(gameRoot, "cstrike", "cl_dlls", "client.dll")) ? "Игра найдена. Можно установить KERN." : "Папка найдена, но client.dll отсутствует.");
    }

    static string? FindGame()
    {
        var roots = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (var key in new[] { @"SOFTWARE\WOW6432Node\Valve\Steam", @"SOFTWARE\Valve\Steam" })
        {
            using var k = Microsoft.Win32.Registry.LocalMachine.OpenSubKey(key);
            var p = k?.GetValue("InstallPath") as string;
            if (!string.IsNullOrWhiteSpace(p)) roots.Add(p);
        }
        using (var k = Microsoft.Win32.Registry.CurrentUser.OpenSubKey(@"Software\Valve\Steam"))
        {
            var p = k?.GetValue("SteamPath") as string;
            if (!string.IsNullOrWhiteSpace(p)) roots.Add(p.Replace('/', '\\'));
        }
        var libs = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (var root in roots)
        {
            libs.Add(root);
            var vdf = Path.Combine(root, "steamapps", "libraryfolders.vdf");
            if (File.Exists(vdf))
            {
                var text = File.ReadAllText(vdf);
                foreach (Match m in Regex.Matches(text, "\"path\"\\s*\"([^\"]+)\""))
                    libs.Add(m.Groups[1].Value.Replace("\\\\", "\\"));
            }
        }
        foreach (var lib in libs)
        {
            var candidate = Path.Combine(lib, "steamapps", "common", "Half-Life");
            if (File.Exists(Path.Combine(candidate, "hl.exe")) && Directory.Exists(Path.Combine(candidate, "cstrike")))
                return candidate;
        }
        return null;
    }

    void Install()
    {
        try
        {
            if (gameRoot is null) { Detect(); if (gameRoot is null) return; }
            var source = Path.Combine(AppContext.BaseDirectory, "payload");
            var dll = Path.Combine(source, "client.dll");
            if (!File.Exists(dll)) { SetStatus("В пакете KERN не найден payload\\client.dll."); return; }
            var targetDir = Path.Combine(gameRoot, "cstrike", "cl_dlls");
            Directory.CreateDirectory(targetDir);
            var target = Path.Combine(targetDir, "client.dll");
            var backup = target + ".kern-original";
            if (!File.Exists(backup) && File.Exists(target)) File.Copy(target, backup);
            File.Copy(dll, target, true);
            var resourceSource = Path.Combine(source, "resource");
            var resourceTarget = Path.Combine(gameRoot, "cstrike", "resource");
            if (Directory.Exists(resourceSource))
            {
                Directory.CreateDirectory(resourceTarget);
                foreach (var f in Directory.GetFiles(resourceSource, "cs16_client_*.res")) File.Copy(f, Path.Combine(resourceTarget, Path.GetFileName(f)), true);
            }
            SetStatus("KERN установлен. Теперь нажми «ЗАПУСТИТЬ ИГРУ».");
        }
        catch (Exception ex) { SetStatus("Ошибка установки: " + ex.Message); }
    }

    void Launch()
    {
        try
        {
            if (gameRoot is null) { Detect(); if (gameRoot is null) return; }
            var exe = Path.Combine(gameRoot, "hl.exe");
            if (!File.Exists(exe)) { SetStatus("Не найден hl.exe."); return; }
            Process.Start(new ProcessStartInfo(exe, "-game cstrike -insecure -dev -console") { WorkingDirectory = gameRoot, UseShellExecute = true });
            SetStatus("Запуск KERN. Для локальной проверки используй map de_dust2 в консоли.");
        }
        catch (Exception ex) { SetStatus("Ошибка запуска: " + ex.Message); }
    }

    void Restore()
    {
        try
        {
            if (gameRoot is null) { Detect(); if (gameRoot is null) return; }
            var target = Path.Combine(gameRoot, "cstrike", "cl_dlls", "client.dll");
            var backup = target + ".kern-original";
            if (!File.Exists(backup)) { SetStatus("Резервная копия не найдена. В Steam запусти проверку файлов игры."); return; }
            File.Copy(backup, target, true);
            SetStatus("Оригинальный client.dll восстановлен.");
        }
        catch (Exception ex) { SetStatus("Ошибка восстановления: " + ex.Message); }
    }
}