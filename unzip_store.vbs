' unzip_store.vbs - unpacks a zip made WITHOUT compression ("store")
' NKPConfig - NKPatcher 1.2 - soilengreen and Claude (Anthropic) 2026-2027
' GNU General Public License version 2, see COPYING.
'
' Usage: cscript //nologo unzip_store.vbs file.zip destination_folder
' It only needs ADODB.Stream and Scripting.FileSystemObject (every Windows
' XP has them), not the zip support of Windows (zipfldr.dll), which WinRAR
' or 7-Zip often turn off.
' Exit code: 0 = OK, 1 = error, 2 = the zip is compressed (not "store").

Option Explicit
Dim fso, s, h, pos, sig, flags, method, csize, nlen, xlen, nm, path, o, n, dest, i

If WScript.Arguments.Count < 2 Then WScript.Quit 1
Set fso = CreateObject("Scripting.FileSystemObject")
dest = fso.GetAbsolutePathName(WScript.Arguments(1))

On Error Resume Next
Set s = CreateObject("ADODB.Stream")
s.Type = 1
s.Open
s.LoadFromFile fso.GetAbsolutePathName(WScript.Arguments(0))
If Err.Number <> 0 Then Fail "cannot read " & WScript.Arguments(0)

Function B(data, i)			' byte i (1 = first)
	B = AscB(MidB(data, i, 1))
End Function

Function U16(data, i)
	U16 = B(data, i) + B(data, i + 1) * 256
End Function

Function U32(data, i)
	U32 = U16(data, i) + U16(data, i + 2) * 65536
End Function

Sub Fail(msg)
	WScript.Echo " unzip_store: " & msg
	WScript.Quit 1
End Sub

Sub MakeDirs(p)
	If p = "" Then Exit Sub
	If fso.FolderExists(p) Then Exit Sub
	MakeDirs fso.GetParentFolderName(p)
	fso.CreateFolder p
End Sub

MakeDirs dest
pos = 0
n = 0
Do
	s.Position = pos
	h = s.Read(30)
	If LenB(h) < 30 Then Exit Do
	sig = U32(h, 1)
	If sig <> 67324752 Then Exit Do		' 50 4B 03 04: local file header
	flags = U16(h, 7)
	method = U16(h, 9)
	csize = U32(h, 19)
	nlen = U16(h, 27)
	xlen = U16(h, 29)
	If method <> 0 Then
		WScript.Echo " unzip_store: the zip is compressed; make it again with no compression (store)."
		WScript.Quit 2
	End If
	If (flags And 8) <> 0 Then Fail "sizes after the data are not supported"

	h = s.Read(nlen)
	nm = ""
	For i = 1 To nlen
		nm = nm & Chr(B(h, i))
	Next
	path = dest & "\" & Replace(nm, "/", "\")

	If Right(nm, 1) = "/" Then
		MakeDirs Left(path, Len(path) - 1)
	Else
		MakeDirs fso.GetParentFolderName(path)
		Set o = CreateObject("ADODB.Stream")
		o.Type = 1
		o.Open
		If csize > 0 Then
			s.Position = pos + 30 + nlen + xlen
			s.CopyTo o, csize
		End If
		o.SaveToFile path, 2		' overwrite
		o.Close
		If Err.Number <> 0 Then Fail "cannot write " & path
	End If
	n = n + 1
	pos = pos + 30 + nlen + xlen + csize
Loop
s.Close
If n = 0 Then Fail "no files found in the zip"
WScript.Quit 0
