from pathlib import Path
import runpy

Import("env")
script = Path(env.subst("$PROJECT_DIR")) / "scripts" / "credentials.py"
runpy.run_path(str(script))["prepare"](env)
