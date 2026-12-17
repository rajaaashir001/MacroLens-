"""MacroLens - start the program:  python macrolens_gui.py"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)


def _sharp_on_windows():
    """Tell Windows this program handles high-DPI itself; otherwise Windows stretches the window and it looks blurry."""
    if sys.platform != "win32":
        return
    try:
        import ctypes
        try:
            ctypes.windll.shcore.SetProcessDpiAwareness(2)      # per-monitor
        except Exception:
            ctypes.windll.user32.SetProcessDPIAware()
    except Exception:
        pass


def main():
    try:
        import tkinter as tk
    except ImportError:
        print("Tkinter is not installed. On Windows/macOS reinstall Python from python.org (tick 'tcl/tk').\n"
              "On Linux run:  sudo apt install python3-tk")
        sys.exit(1)
    from gui.app import App
    _sharp_on_windows()
    root = tk.Tk()
    App(root, os.path.join(HERE, "data"))
    root.mainloop()


if __name__ == "__main__":
    main()
