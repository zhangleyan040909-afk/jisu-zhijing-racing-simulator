"""Expose the actual car builder & FSurface methods to a standalone recorder."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "Source/Shanghai/Private"
TMP = Path(sys.argv[1]) if len(sys.argv)>1 else ROOT / ".local/v70"
TMP.mkdir(exist_ok=True, parents=True)

car = (SRC / "ShanghaiCar.inl").read_text(encoding="utf-8")
geom = (SRC / "ShanghaiGeometry.cpp").read_text(encoding="utf-8")
# Use the real dry material and casing builders. Only their UE includes
# are supplied by the lightweight recording types in Showroom.cpp.
finish = (SRC / "ShanghaiFinish.h").read_text(encoding="utf-8")
build = car[:car.index("void AShanghaiCar::HardwareClay")]
build = build.replace('#include "ShanghaiFinish.h"',
                      '#include "Sim/CoachFinish.h"\n' + finish[finish.index("namespace ShanghaiFinish"):])
(TMP / "Builder.inl").write_text(build,encoding="utf-8")

race = (SRC / "ShanghaiRace.h").read_text(encoding="utf-8")
decl = race.index("struct FShanghaiCasing")
casing = (SRC / "ShanghaiCasing.cpp").read_text(encoding="utf-8")
(TMP / "Casing.inl").write_text(race[decl:race.index("\n};",decl)+3] + "\n" +
                                casing[casing.index("namespace ShanghaiBelt"):],encoding="utf-8")
quad = geom.index("void Quad(",geom.index("struct FSurface"))
upload = geom.index("void Upload(",quad)
(TMP / "Methods.inl").write_text(geom[quad:upload],encoding="utf-8")
