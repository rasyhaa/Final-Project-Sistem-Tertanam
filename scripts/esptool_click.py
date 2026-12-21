"""Keep esptool 5.0.0-dev1 on the system Click 8.1 without changing PlatformIO."""
from importlib.metadata import distributions, version
from pathlib import Path

Import("env")

system = Path("/usr/lib/python3/dist-packages")
if tuple(map(int, version("click").split(".")[:2])) >= (8, 2) and any(
    pkg.name.lower() == "click" and pkg.version.startswith("8.1.")
    for pkg in distributions(path=[str(system)])
):
    # Expose only Click, not all distro Python packages, to build/upload subprocesses.
    compat = Path(env.subst("$BUILD_DIR")) / "esptool-deps"
    compat.mkdir(parents=True, exist_ok=True)
    link = compat / "click"
    if not link.is_symlink():
        link.symlink_to(system / "click", target_is_directory=True)
    env.PrependENVPath("PYTHONPATH", str(compat))
