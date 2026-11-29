using System;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Windows.Forms;

internal static class TankticsSetup
{
    [STAThread]
    private static void Main()
    {
        string folder = Path.Combine(Path.GetTempPath(), "Tanktics-Setup-" + Guid.NewGuid().ToString("N"));
        string script = Path.Combine(folder, "install-windows.ps1");
        try
        {
            Directory.CreateDirectory(folder);
            using (Stream source = Assembly.GetExecutingAssembly().GetManifestResourceStream("Tanktics.Install"))
            using (FileStream output = new FileStream(script, FileMode.CreateNew, FileAccess.Write))
                source.CopyTo(output);
            string revision;
            using (var reader = new StreamReader(Assembly.GetExecutingAssembly().GetManifestResourceStream("Tanktics.Revision")))
                revision = reader.ReadToEnd().Trim();
            if (!System.Text.RegularExpressions.Regex.IsMatch(revision, "^[a-f0-9]{40}$"))
                throw new InvalidDataException("The installer source identity is invalid.");
            string powershell = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.System), @"WindowsPowerShell\v1.0\powershell.exe");
            var start = new ProcessStartInfo(powershell, "-NoProfile -STA -ExecutionPolicy Bypass -File \"" + script + "\" -SourceRevision " + revision);
            start.UseShellExecute = false;
            start.CreateNoWindow = true;
            start.WindowStyle = ProcessWindowStyle.Hidden;
            using (Process child = Process.Start(start)) child.WaitForExit();
        }
        catch (Exception error)
        {
            MessageBox.Show(error.Message, "Tanktics setup", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
        finally
        {
            if (File.Exists(script)) File.Delete(script);
            if (Directory.Exists(folder)) Directory.Delete(folder);
        }
    }
}
