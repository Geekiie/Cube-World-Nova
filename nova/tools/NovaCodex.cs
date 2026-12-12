using System;
using System.Diagnostics;
using System.IO;
using System.Windows.Forms;

// NovaPlan fingerprints the two hosts by filename. Leave those names intact
// inside the preview, and always start the client in its own working directory.
internal static class NovaCodex {
    [STAThread]
    static int Main() {
        try {
            string root = Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "..", "Play Nova Codex"));
            string client = Path.Combine(root, "NovaCube.exe");
            if (!File.Exists(client) || !File.Exists(Path.Combine(root, "nova", "codex-preview.json")))
                throw new FileNotFoundException("The combat preview is missing from " + root);
            Process.Start(new ProcessStartInfo(client) { WorkingDirectory = root, UseShellExecute = false });
            return 0;
        } catch (Exception ex) {
            MessageBox.Show(ex.Message, "Nova Codex", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return 1;
        }
    }
}
