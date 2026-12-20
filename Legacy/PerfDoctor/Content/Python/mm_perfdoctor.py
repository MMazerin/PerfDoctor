from pathlib import Path
import os
import unreal as ue
from mm_perf_report import report


def saved():
    return Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()))


def capture():
    world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
    ue.SystemLibrary.execute_console_command(world, "csvprofile frames=600")
    ue.log("Capture demandée / Capture requested · 600")


def analyze(fps):
    try:
        files = (saved() / "Profiling/CSV").glob("*.csv")
        source = max(files, key=lambda p: p.stat().st_mtime, default=None)
        if not source:
            raise ValueError("Aucun CSV / No CSV")
        output = report(source, fps, saved() / "PerfDoctor")
        ue.log(str(output))
        os.startfile(str(output))
    except (OSError, ValueError) as error:
        ue.EditorDialog.show_message("mm. PerfDoctor", "Échec / Failed · " + str(error),
                                     ue.AppMsgType.OK)


def install():
    menus = ue.ToolMenus.get()
    if not menus:
        return
    root = menus.extend_menu("LevelEditor.MainMenu.Tools")
    menu = root.add_sub_menu("MMPerfDoctor", "MMPerfDoctor", "MMPerfDoctor",
                             "mm. PerfDoctor", "Diagnostic / Diagnostics")
    actions = [("Capturer 600 images hors antenne / Capture 600 frames off air", "capture()")]
    for fps in (23.976, 24, 25, 29.97, 30, 50, 59.94, 60, 90, 120):
        actions.append((f"Dernier CSV / Latest CSV · {fps} fps", f"analyze({fps})"))
    for i, (label, action) in enumerate(actions):
        entry = ue.ToolMenuEntry(name=f"MMPerf{i}", type=ue.MultiBlockType.MENU_ENTRY)
        entry.set_label(label)
        entry.set_string_command(ue.ToolMenuStringCommandType.PYTHON, "",
                                 "import mm_perfdoctor; mm_perfdoctor." + action)
        menu.add_menu_entry("Performance", entry)
    menus.refresh_all_widgets()
