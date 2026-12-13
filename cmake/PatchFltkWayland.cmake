# SPDX-License-Identifier: MIT
# Copyright (C) 2026 davoda1
# FLTK 1.4.5 creates a partial seat when the clipboard manager appears first.
# Its output list is initialized only when the compositor supplies a wl_seat.
set(driver "${CPV_FLTK_SOURCE_DIR}/src/drivers/Wayland/Fl_Wayland_Screen_Driver.cxx")
file(READ "${driver}" source)
set(original "if (wl_list_empty(&seat->pointer_outputs)) return;")
set(guarded "if (!seat->wl_pointer || wl_list_empty(&seat->pointer_outputs)) return;")
string(FIND "${source}" "${guarded}" applied)
if(NOT applied EQUAL -1)
  return()
endif()
string(FIND "${source}" "${original}" first)
string(FIND "${source}" "${original}" last REVERSE)
if(first EQUAL -1 OR NOT first EQUAL last)
  message(FATAL_ERROR "Pinned FLTK Wayland cursor patch context is missing or ambiguous")
endif()
string(REPLACE "${original}" "${guarded}" source "${source}")
file(WRITE "${driver}" "${source}")
