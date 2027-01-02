[Setup]
AppName=Orange Engine
AppVersion=0.13.2
DefaultDirName={autopf}\OrangeEngine
OutputDir=.
OutputBaseFilename=orange-engine-setup
ArchitecturesInstallIn64BitMode=x64

[Files]
Source: ..\build\src\Release\orange_engine.exe; DestDir: {app}

[Icons]
Name: {autodesktop}\Orange Engine; Filename: {app}\orange_engine.exe
