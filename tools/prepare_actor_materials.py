"""Stage a playable app tree with missing material caches for the requested CMP actors."""
import argparse
import hashlib
from pathlib import Path, PureWindowsPath
import subprocess
import tempfile

from build_original_model_cache import convert


def lookup(directory, name):
    matches = [path for path in directory.iterdir() if path.name.casefold() == name.casefold()]
    if len(matches) > 1:
        raise ValueError(f"ambiguous asset {directory / name}")
    return matches[0] if matches else None


def material_source(app, probe, actor):
    lines = subprocess.check_output([probe, "--resources", app / "Messiah.cmp", str(actor)], text=True)
    name = PureWindowsPath(lines.splitlines()[-1].split(" path=", 1)[1]).with_suffix(".dcr")
    if name.anchor or ".." in name.parts:
        raise ValueError(f"invalid CMP model path {name}")
    path = app
    for part in name.parts:
        path = lookup(path, part)
        if path is None:
            raise FileNotFoundError(name)
    return path


def prepare(app, destination, probe, actors):
    app = app.resolve(strict=True)
    destination = destination.absolute()
    if destination.resolve().is_relative_to(app) or destination.exists() or destination.is_symlink():
        raise ValueError("select a new staging directory outside the original installation")
    generated = {}
    for actor in actors:
        source = material_source(app, probe, actor)
        cache = source.with_suffix(".000max")
        if cache in generated or lookup(source.parent, cache.name):
            continue
        generated[cache] = convert(app / "MessiahD3D.exe", source)
    # Mirror only ancestors of generated files. All original files stay in the installation.
    branches = {app}
    for cache in generated:
        parent = cache.parent
        while parent != app:
            branches.add(parent)
            parent = parent.parent
    with tempfile.TemporaryDirectory(dir=destination.parent) as temporary:
        staging = Path(temporary) / "app"
        staging.mkdir()
        for branch in sorted(branches, key=lambda path: len(path.parts)):
            directory = staging / branch.relative_to(app)
            for item in branch.iterdir():
                target = directory / item.name
                if item in branches:
                    target.mkdir()
                else:
                    target.symlink_to(item, target_is_directory=item.is_dir())
        for cache, data in generated.items():
            name = cache.relative_to(app)
            with (staging / name).open("xb") as output:
                output.write(data)
            print(f"{name} {len(data)} bytes SHA-256 {hashlib.sha256(data).hexdigest()}")
        destination.mkdir()
        staging.replace(destination)
    print(f"Staged {len(generated)} generated caches in {destination}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("app", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("actors", nargs="+", type=int)
    parser.add_argument("--probe", type=Path, default=Path("build/native-host/messiah_model_probe"))
    args = parser.parse_args()
    prepare(args.app, args.destination, args.probe.resolve(strict=True), args.actors)
