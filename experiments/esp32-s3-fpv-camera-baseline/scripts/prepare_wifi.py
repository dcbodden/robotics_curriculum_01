from pathlib import Path
import runpy

Import("env")
script = Path(env.subst("$PROJECT_DIR")) / "scripts" / "credentials.py"
runpy.run_path(str(script))["prepare"](env)

if env.subst("$PIOENV").startswith("reference-camera"):
    framework = Path(env.PioPlatform().get_package_dir("framework-arduinoespressif32"))
    example = framework / "libraries/ESP32/examples/Camera/CameraWebServer"
    env.Append(CPPPATH=[str(example)])
