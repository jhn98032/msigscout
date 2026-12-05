#
# Written by Johan Henriksson. Copyright (C) 2024-2025.
#
from sys import platform
from build import FORCE_QT5,FORCE_QT6,AUTODETECT

#-----------------------------#
# Configuration section
g_parallel_builds = 4
g_dest_path = "/usr/local"
g_verbose = False
g_debugBuild = False
g_exeName = "msigscout"
g_qtVersionToUse = FORCE_QT6
g_qmakeQt4 = ""
g_qmakeQt5 = ""
g_qmakeQt6 = "qmake6"
g_testDirs = [
            "tests/cli_test" ]
g_mainSrcDir = ["./src" ]
g_requiredPrograms = ["make", "gcc" ]
MIN_QT_VER = "5.0.0"
#-----------------------------#

