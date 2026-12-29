$ErrorActionPreference = "Stop"

New-Item -ItemType File -Path private | Out-Null
$Acl = Get-Acl -LiteralPath private
$Rule = [System.Security.AccessControl.FileSystemAccessRule]::new(
  [System.Security.Principal.WindowsIdentity]::GetCurrent().User,
  [System.Security.AccessControl.FileSystemRights]::ReadData,
  [System.Security.AccessControl.AccessControlType]::Deny)
$Acl.AddAccessRule($Rule)
Set-Acl -LiteralPath private -AclObject $Acl
