"""Compile and run the native inn conversation fixture from an x86 MSVC developer prompt."""
import argparse
from pathlib import Path
import re
import subprocess
import tempfile


def method(source, signature):
    # These out-of-line methods end with an unindented closing brace.
    start = source.index("\n" + signature + "(") + 1
    end = source.index("\n}", start) + 2
    return source[start:end] + "\n"


def check(composed, alpha):
    def read(relative):
        path = composed / relative
        return (path if path.is_file() else alpha / relative).read_text(encoding="utf-8")

    controller = read("src/cube/GameController.cpp")
    residents = read("src/cube/WollayResidents.cpp")
    widget = read("src/cube/widgets/SpeechWidget.cpp")
    sky = read("src/cube/WollaySky.cpp")
    relic_methods = ("namespace sky {\n"
                     + next(line + "\n" for line in sky.splitlines() if line.startswith("constexpr unsigned RelicMark="))
                     + method(sky, "Item relic") + method(sky, "int relicIndex") + "}\n")
    travel = ""
    family_methods=""
    freight_methods=""
    if "bool regionalWard(" in residents:
        roster=residents[residents.index("constexpr Resident residents[]"):residents.index("bool disputant(")]
        names=re.findall(r'\{\w+, "([^"]+)", Race',roster)
        assert len(names)==12
        family_methods=('struct {const char *name;} residents[]={' + ",".join('{"'+name+'"}' for name in names)+'};\n'
                        + method(residents,"bool regionalWard") + method(residents,"const wchar_t *address")
                        + method(residents,"const wchar_t *localTradeTalk"))
    if "counterTalk(w,speaker,role,flags)" in residents:
        counters = read("src/cube/WardCounterMemory.inl")
        family_methods += (method(counters, "std::string buyerName")
                           + method(counters, "const wchar_t *counterTalk"))
    if "freightLine(w,speaker,interacting)" in residents:
        freight=read("src/cube/TradingFactors.inl")
        seats=next(line for line in freight.splitlines() if line.startswith("constexpr int FactorSeat="))
        freight_methods="#define FIXTURE_HAS_FREIGHT 1\n"+seats+"\n"+method(freight,"static const wchar_t *freightLine")
        if "waybill names the city" in freight:
            freight_methods="#define NOVA_REGIONAL_FREIGHT 1\n"+freight_methods
    for filename, signature in (("WollayCrown.cpp", "const wchar_t *crownTravelLine"),
                                ("WollayPilgrims.cpp", "const wchar_t *pilgrimLine")):
        relative = Path("src/cube") / filename
        if (composed / relative).is_file() or (alpha / relative).is_file():
            travel += method(read(relative), signature)
    if "houseDutyLine(tag)" in residents:
        travel += method(read("src/cube/WollayCrown.cpp"), "const wchar_t *houseDutyLine")
    if "portDutyLine(" in residents:
        travel += method(read("src/cube/WollayCrown.cpp"), "const wchar_t *portDutyLine")
    if "portLine(speaker." in residents:
        travel += method(read("src/cube/WollayPilgrims.cpp"), "const wchar_t *portLine")
    source = (
        relic_methods + method(read("src/cube/Speech.cpp"), "void Dialog::write")
        + method(widget, "bool SpeechWidget::isDialogFinished")
        + method(widget, "int SpeechWidget::getDialogDuration")
        + "namespace wollay {\n"
        + travel
        + family_methods
        + freight_methods
        + next(line + "\n" for line in residents.splitlines() if line.startswith("bool disputant("))
        + method(residents, "bool beside")
        + method(residents, "const wchar_t *wardLine")
        + "}\n"
        + method(controller, "void GameController::clearNearbySpeech")
        + method(controller, "bool GameController::speakNearby")
        + method(controller, "void GameController::updateNearbySpeech")
    )
    fixture = Path(__file__).with_name("inn_speech.cpp").resolve()
    with tempfile.TemporaryDirectory(prefix="nova-inn-check-") as name:
        work = Path(name)
        conversion = method(read("plasma/src/plasma/Engine.cpp"), "std::string narrowString") if "narrowString(" in source else ""
        (work / "inn_conversion.inc").write_text(conversion, encoding="utf-8")
        if "nova::FieldRecord" in source:
            source = "#define FIXTURE_HAS_REPORTS 1\n" + source
        if '"ward-bell-direction"' in source:
            source = "#define FIXTURE_HAS_BELL_DIRECTION 1\n" + source
        if "canHear(offset, distance)" in source:
            source = "#define FIXTURE_HAS_AUDIBILITY 1\n" + source
        if "m_livingSpeechAtFind" in source:
            source = "#define FIXTURE_HAS_FIND_ANCHOR 1\n" + source
        if "CarryingBowl" in residents:
            service = (method(residents, "Point place") + method(residents, "bool beside")
                       + method(residents, "void wardBarter"))
            (work / "inn_service.inc").write_text(service, encoding="utf-8")
            source = "#define FIXTURE_HAS_KITCHEN 1\n" + source
        (work / "inn_methods.inc").write_text(source, encoding="utf-8")
        exe = work / "inn-check.exe"
        includes = [work, composed / "nova-engine", alpha / "nova-engine", composed / "include",
                    alpha / "include", alpha / "plasma/include"]
        subprocess.run(["cl", "/nologo", "/std:c++17", "/EHsc", "/DNOMINMAX",
                        *("/I" + str(path) for path in includes), str(fixture), "/Fe:" + str(exe)],
                       cwd=work, check=True)
        subprocess.run([str(exe)], cwd=work, check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--composed", type=Path, required=True)
    parser.add_argument("--alpha", type=Path, required=True)
    args = parser.parse_args()
    check(args.composed.resolve(), args.alpha.resolve())
