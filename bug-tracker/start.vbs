Option Explicit
Dim shell, files, folder, server
Set shell = CreateObject("WScript.Shell")
Set files = CreateObject("Scripting.FileSystemObject")
folder = files.GetParentFolderName(WScript.ScriptFullName)
server = files.BuildPath(folder, "server.cjs")
shell.Run "node """ & server & """ --open --lan", 0, False
