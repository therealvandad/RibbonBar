from pathlib import Path
import plistlib
label='local.ribbonbar.RibbonBar'
file=Path.home()/'Library/LaunchAgents'/(label+'.plist')
settings=dict(Label=label,ProgramArguments=[str(Path.home()/'Applications/RibbonBar.app/Contents/MacOS/RibbonBar')],RunAtLoad=True,KeepAlive=dict(SuccessfulExit=False),ThrottleInterval=20,LimitLoadToSessionType='Aqua',ProcessType='Interactive')
file.write_bytes(plistlib.dumps(settings))
