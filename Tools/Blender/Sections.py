"""Expose the actual car builder & FSurface methods to a standalone recorder."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "Source/Shanghai/Private"
TMP = ROOT / ".local/v70"
TMP.mkdir(exist_ok=True, parents=True)

car = (SRC / "ShanghaiCar.inl").read_text(encoding="utf-8")
geom = (SRC / "ShanghaiGeometry.cpp").read_text(encoding="utf-8")
(TMP / "Builder.inl").write_text(car[:car.index("void AShanghaiCar::HardwareClay")],encoding="utf-8")
quad = geom.index("void Quad(",geom.index("struct FSurface"))
upload = geom.index("void Upload(",quad)
(TMP / "Methods.inl").write_text(geom[quad:upload],encoding="utf-8")
