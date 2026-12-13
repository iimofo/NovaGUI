param([Parameter(Mandatory=$true)][string]$Gallery,[switch]$Physical)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes
$process = Start-Process -FilePath $Gallery -ArgumentList '--uia' -PassThru
try {
    for ($i = 0; $i -lt 50; ++$i) {
        Start-Sleep -Milliseconds 100
        $process.Refresh()
        if ($process.MainWindowTitle -eq 'NovaGUI Widget Gallery') { break }
    }
    Start-Sleep -Milliseconds 500
    $root = [System.Windows.Automation.AutomationElement]::FromHandle($process.MainWindowHandle)
    function Find-NovaWidget([string]$Name) {
        $condition = [System.Windows.Automation.PropertyCondition]::new([System.Windows.Automation.AutomationElement]::NameProperty,$Name)
        $element = $root.FindFirst([System.Windows.Automation.TreeScope]::Descendants,$condition)
        if (!$element) { throw "Missing widget $Name" }
        return $element
    }
    function Invoke-NovaWidget([string]$Name) {
        $item = Find-NovaWidget $Name
        $item.GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern).Invoke()
        Start-Sleep -Milliseconds 230
    }
    $theme = Find-NovaWidget 'Theme'
    $theme.Current | Select-Object Name,AutomationId,FrameworkId,BoundingRectangle | Format-List | Out-Host
    if ($theme.Current.AutomationId -ne '102' -or $theme.Current.BoundingRectangle.Width -le 0) { throw 'Bounds or ID' }
    if ((Find-NovaWidget 'Locked').Current.IsEnabled) { throw 'Disabled state' }
    $toggle = (Find-NovaWidget 'Live sync').GetCurrentPattern([System.Windows.Automation.TogglePattern]::Pattern)
    $toggle.Current.ToggleState | Out-Host
    $live = Find-NovaWidget 'Live sync'
    $live.SetFocus()
    Start-Sleep -Milliseconds 250
    if (!$live.Current.HasKeyboardFocus) { throw 'Keyboard focus' }
    if ($Physical) {
        'Press Space once with the Gallery active'
        for ($i=0;$i -lt 240 -and $toggle.Current.ToggleState -ne 'Off';++$i) { Start-Sleep -Milliseconds 250 }
        if ($toggle.Current.ToggleState -ne 'Off') { throw 'No toggle observed' }
        'Manual toggle observed'
        return
    }
    Add-Type -TypeDefinition 'using System; using System.Runtime.InteropServices; public class NovaKeys { [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr window, uint msg, int key, uint flags); }'
    [NovaKeys]::PostMessageW($process.MainWindowHandle,256,32,0x390001) | Out-Null
    [NovaKeys]::PostMessageW($process.MainWindowHandle,257,32,3224961025) | Out-Null
    Start-Sleep -Milliseconds 250
    if ($toggle.Current.ToggleState -ne 'Off') { throw 'Posted Space activation' }
    $toggle.Toggle()
    Start-Sleep -Milliseconds 220
    if ($toggle.Current.ToggleState -ne 'On') { throw 'Toggle on' }
    $toggle.Toggle()
    Start-Sleep -Milliseconds 220
    if ($toggle.Current.ToggleState -ne 'Off') { throw 'Toggle' }
    $slider = (Find-NovaWidget 'Volume').GetCurrentPattern([System.Windows.Automation.RangeValuePattern]::Pattern)
    $slider.SetValue(0.4)
    Start-Sleep -Milliseconds 200
    if ([Math]::Abs($slider.Current.Value - 0.4) -gt 0.01) { throw 'Range' }
    $theme.GetCurrentPattern([System.Windows.Automation.ExpandCollapsePattern]::Pattern).Expand()
    Start-Sleep -Milliseconds 250
    Invoke-NovaWidget 'Dark'
    Invoke-NovaWidget 'Data table'
    $collection = $root.FindFirst([System.Windows.Automation.TreeScope]::Descendants,[System.Windows.Automation.PropertyCondition]::new([System.Windows.Automation.AutomationElement]::AutomationIdProperty,'420'))
    $grid = $collection.GetCurrentPattern([System.Windows.Automation.GridPattern]::Pattern)
    if ($grid.Current.RowCount -ne 10000 -or $grid.Current.ColumnCount -ne 4) { throw 'Grid dimensions' }
    $grid.GetItem(0,0).Current.Name
    $table = $collection.GetCurrentPattern([System.Windows.Automation.TablePattern]::Pattern)
    if ($table.Current.GetColumnHeaders().Length -ne 4) { throw 'Headers' }
    $row = Find-NovaWidget 'Workspace 1000000'
    $row.GetCurrentPattern([System.Windows.Automation.SelectionItemPattern]::Pattern).Select()
    Start-Sleep -Milliseconds 230
    if ($collection.GetCurrentPattern([System.Windows.Automation.SelectionPattern]::Pattern).Current.GetSelection().Length -ne 1) {throw 'Selection'}
    $collection.GetCurrentPattern([System.Windows.Automation.ScrollPattern]::Pattern).SetScrollPercent(-1,25)
    Start-Sleep -Milliseconds 230
    $edit = Find-NovaWidget 'Filter rows'
    $edit.GetCurrentPattern([System.Windows.Automation.ValuePattern]::Pattern).SetValue('Berlin')
    Start-Sleep -Milliseconds 400
    if ($grid.Current.RowCount -ne 1667) { throw "Filter $($grid.Current.RowCount)" }
    Invoke-NovaWidget 'Text & pickers'
    if (!(Find-NovaWidget 'Password').Current.IsPassword) { throw 'Password flag' }
    'UI Automation passed'
} finally {
    if (!$process.HasExited) { $process.CloseMainWindow() | Out-Null }
}
