{
 "patcher": {
  "fileversion": 1,
  "appversion": {
   "major": 8,
   "minor": 5,
   "revision": 5,
   "architecture": "x64",
   "modernui": 1
  },
  "classnamespace": "box",
  "rect": [
   60,
   80,
   2200,
   900
  ],
  "openinpresentation": 1,
  "default_fontsize": 10.0,
  "default_fontface": 0,
  "default_fontname": "Arial",
  "gridonopen": 1,
  "gridsize": [
   8.0,
   8.0
  ],
  "gridsnaponopen": 1,
  "devicewidth": 910.0,
  "description": "CarbonSwapper — browse, preview in place, shape, replace.",
  "boxes": [
   {
    "box": {
     "id": "obj-57",
     "maxclass": "panel",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      1730,
      122,
      90,
      164
     ],
     "presentation": 1,
     "presentation_rect": [
      618,
      2,
      90,
      164
     ],
     "bgcolor": [
      0.11,
      0.115,
      0.125,
      1
     ],
     "rounded": 4,
     "background": 1,
     "ignoreclick": 1,
     "border": 0
    }
   },
   {
    "box": {
     "id": "obj-1",
     "maxclass": "panel",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      1730,
      20,
      290,
      164
     ],
     "presentation": 1,
     "presentation_rect": [
      2,
      2,
      290,
      164
     ],
     "bgcolor": [
      0.11,
      0.115,
      0.125,
      1
     ],
     "rounded": 4,
     "background": 1,
     "ignoreclick": 1,
     "border": 0
    }
   },
   {
    "box": {
     "id": "obj-2",
     "maxclass": "panel",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      1730,
      54,
      318,
      164
     ],
     "presentation": 1,
     "presentation_rect": [
      296,
      2,
      318,
      164
     ],
     "bgcolor": [
      0.11,
      0.115,
      0.125,
      1
     ],
     "rounded": 4,
     "background": 1,
     "ignoreclick": 1,
     "border": 0
    }
   },
   {
    "box": {
     "id": "obj-3",
     "maxclass": "panel",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      1730,
      88,
      196,
      164
     ],
     "presentation": 1,
     "presentation_rect": [
      712,
      2,
      196,
      164
     ],
     "bgcolor": [
      0.11,
      0.115,
      0.125,
      1
     ],
     "rounded": 4,
     "background": 1,
     "ignoreclick": 1,
     "border": 0
    }
   },
   {
    "box": {
     "id": "obj-4",
     "maxclass": "textedit",
     "numinlets": 1,
     "numoutlets": 4,
     "outlettype": [
      "",
      "int",
      "",
      ""
     ],
     "patching_rect": [
      20,
      20,
      128,
      18
     ],
     "presentation": 1,
     "presentation_rect": [
      8,
      7,
      128,
      18
     ],
     "lines": 1,
     "fontsize": 10.0,
     "bgcolor": [
      0.075,
      0.078,
      0.086,
      1.0
     ],
     "textcolor": [
      0.91,
      0.91,
      0.918,
      1.0
     ],
     "bordercolor": [
      0.2,
      0.21,
      0.23,
      1
     ],
     "rounded": 2,
     "hint": "Search  (e.g. pad warm)",
     "keymode": 1,
     "outputmode": 1,
     "varname": "search"
    }
   },
   {
    "box": {
     "id": "obj-5",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      20,
      54,
      20,
      18
     ],
     "parameter_enable": 1,
     "varname": "Favorites Only",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Favorites Only",
       "parameter_shortname": "Favorites Only",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_initial": [
        0
       ],
       "parameter_initial_enable": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "☆",
     "texton": "★",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.075,
      0.078,
      0.086,
      1.0
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-6",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      20,
      88,
      20,
      18
     ],
     "presentation": 1,
     "presentation_rect": [
      138,
      7,
      20,
      18
     ],
     "parameter_enable": 1,
     "varname": "Clear",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Clear",
       "parameter_shortname": "Clear",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "×",
     "texton": "×",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-7",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      20,
      122,
      60,
      18
     ],
     "presentation": 1,
     "presentation_rect": [
      162,
      7,
      60,
      18
     ],
     "parameter_enable": 1,
     "varname": "Folder",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Folder",
       "parameter_shortname": "Folder",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "Folder…",
     "texton": "Folder…",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-8",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      20,
      156,
      58,
      18
     ],
     "presentation": 1,
     "presentation_rect": [
      226,
      7,
      58,
      18
     ],
     "parameter_enable": 1,
     "varname": "Parent",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Parent",
       "parameter_shortname": "Parent",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "↑  Up",
     "texton": "↑  Up",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-9",
     "maxclass": "jsui",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      20,
      190,
      276,
      108
     ],
     "presentation": 1,
     "presentation_rect": [
      8,
      29,
      276,
      108
     ],
     "filename": "lssList.js",
     "jsuitype": "js",
     "nofsaa": 0,
     "varname": "list"
    }
   },
   {
    "box": {
     "id": "obj-10",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      20,
      224,
      26,
      44
     ],
     "parameter_enable": 1,
     "varname": "Prev",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Prev",
       "parameter_shortname": "Prev",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "▲",
     "texton": "▲",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-11",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      20,
      258,
      26,
      44
     ],
     "parameter_enable": 1,
     "varname": "Next",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Next",
       "parameter_shortname": "Next",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "▼",
     "texton": "▼",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-12",
     "maxclass": "live.drop",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      20,
      292,
      104,
      18
     ],
     "parameter_enable": 1,
     "varname": "Drop",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Drop",
       "parameter_shortname": "Drop",
       "parameter_type": 4,
       "parameter_invisible": 2
      }
     },
     "fontsize": 9.0,
     "legend": "Drop folder / file",
     "textcolor": [
      0.91,
      0.91,
      0.92,
      1
     ],
     "bgcolor": [
      0.19,
      0.2,
      0.22,
      1
     ],
     "bordercolor": [
      0.3,
      0.31,
      0.34,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-13",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      20,
      326,
      24,
      18
     ],
     "presentation": 1,
     "presentation_rect": [
      42,
      143,
      24,
      18
     ],
     "parameter_enable": 1,
     "varname": "Favorite",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Favorite",
       "parameter_shortname": "Favorite",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_initial": [
        0
       ],
       "parameter_initial_enable": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "☆",
     "texton": "★",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.075,
      0.078,
      0.086,
      1.0
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-14",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      20,
      360,
      58,
      18
     ],
     "presentation": 1,
     "presentation_rect": [
      226,
      143,
      58,
      18
     ],
     "parameter_enable": 1,
     "varname": "Rescan",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Rescan",
       "parameter_shortname": "Rescan",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "Rescan",
     "texton": "Rescan",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-15",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      20,
      394,
      30,
      18
     ],
     "presentation": 1,
     "presentation_rect": [
      8,
      143,
      30,
      18
     ],
     "parameter_enable": 1,
     "varname": "Expand",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Expand",
       "parameter_shortname": "Expand",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "⤢",
     "texton": "⤢",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-16",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      20,
      428,
      104,
      16
     ],
     "presentation": 1,
     "presentation_rect": [
      70,
      144,
      104,
      16
     ],
     "text": "– / –",
     "fontsize": 11.0,
     "textcolor": [
      0.91,
      0.91,
      0.918,
      1.0
     ],
     "textjustification": 2,
     "fontface": 1
    }
   },
   {
    "box": {
     "id": "obj-17",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      210,
      20,
      126,
      14
     ],
     "presentation": 1,
     "presentation_rect": [
      300,
      7,
      126,
      14
     ],
     "text": "No sample",
     "fontsize": 10.0,
     "textcolor": [
      0.91,
      0.91,
      0.918,
      1.0
     ],
     "textjustification": 0,
     "fontface": 1
    }
   },
   {
    "box": {
     "id": "obj-18",
     "maxclass": "live.tab",
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "",
      "",
      "float"
     ],
     "patching_rect": [
      210,
      54,
      180,
      18
     ],
     "presentation": 1,
     "presentation_rect": [
      430,
      5,
      180,
      18
     ],
     "parameter_enable": 1,
     "varname": "Length Mode",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Length Mode",
       "parameter_shortname": "Length Mode",
       "parameter_type": 2,
       "parameter_enum": [
        "Full",
        "Match",
        "Set"
       ],
       "parameter_mmax": 2,
       "parameter_initial": [
        0
       ],
       "parameter_initial_enable": 1
      }
     },
     "num_lines_patching": 1,
     "num_lines_presentation": 1,
     "fontsize": 9.0
    }
   },
   {
    "box": {
     "id": "obj-19",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      210,
      88,
      104,
      14
     ],
     "text": "",
     "fontsize": 8.0,
     "textcolor": [
      0.541,
      0.553,
      0.576,
      1.0
     ],
     "textjustification": 2
    }
   },
   {
    "box": {
     "id": "obj-20",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      210,
      122,
      1,
      1
     ],
     "parameter_enable": 1,
     "varname": "Overlay",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Overlay",
       "parameter_shortname": "Overlay",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_initial": [
        0
       ],
       "parameter_initial_enable": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "Ovl",
     "texton": "Ovl",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.075,
      0.078,
      0.086,
      1.0
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-21",
     "maxclass": "live.numbox",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "patching_rect": [
      210,
      156,
      1,
      1
     ],
     "parameter_enable": 1,
     "varname": "Blur",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Blur",
       "parameter_shortname": "Blur",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_initial": [
        40.0
       ],
       "parameter_initial_enable": 1,
       "parameter_unitstyle": 0
      }
     },
     "fontsize": 9.0
    }
   },
   {
    "box": {
     "id": "obj-22",
     "maxclass": "live.numbox",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "patching_rect": [
      210,
      190,
      1,
      1
     ],
     "parameter_enable": 1,
     "varname": "Mix",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Mix",
       "parameter_shortname": "Mix",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_initial": [
        45.0
       ],
       "parameter_initial_enable": 1,
       "parameter_unitstyle": 0
      }
     },
     "fontsize": 9.0
    }
   },
   {
    "box": {
     "id": "obj-23",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      210,
      224,
      1,
      1
     ],
     "parameter_enable": 1,
     "varname": "Wave Size",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Wave Size",
       "parameter_shortname": "Wave Size",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "Full",
     "texton": "Full",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-24",
     "maxclass": "jsui",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      210,
      258,
      310,
      78
     ],
     "presentation": 1,
     "presentation_rect": [
      300,
      27,
      310,
      78
     ],
     "filename": "lssWave.js",
     "jsuitype": "js",
     "varname": "wave"
    }
   },
   {
    "box": {
     "id": "obj-25",
     "maxclass": "live.dial",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "patching_rect": [
      210,
      292,
      44,
      54
     ],
     "presentation": 1,
     "presentation_rect": [
      345,
      108,
      44,
      54
     ],
     "parameter_enable": 1,
     "varname": "End",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "End",
       "parameter_shortname": "End",
       "parameter_type": 0,
       "parameter_mmin": 10.0,
       "parameter_mmax": 30000.0,
       "parameter_initial": [
        1000.0
       ],
       "parameter_initial_enable": 1,
       "parameter_unitstyle": 2,
       "parameter_exponent": 3.0
      }
     },
     "showname": 1,
     "shownumber": 1,
     "fontsize": 9.0,
     "textcolor": [
      0.91,
      0.91,
      0.92,
      1
     ],
     "dialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "activedialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "fgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activefgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "needlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ],
     "activeneedlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-26",
     "maxclass": "live.dial",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "patching_rect": [
      210,
      326,
      44,
      54
     ],
     "presentation": 1,
     "presentation_rect": [
      390,
      108,
      44,
      54
     ],
     "parameter_enable": 1,
     "varname": "Pitch",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Pitch",
       "parameter_shortname": "Semitones",
       "parameter_type": 0,
       "parameter_mmin": -12.0,
       "parameter_mmax": 12.0,
       "parameter_initial": [
        0.0
       ],
       "parameter_initial_enable": 1,
       "parameter_unitstyle": 7
      }
     },
     "showname": 1,
     "shownumber": 1,
     "fontsize": 9.0,
     "textcolor": [
      0.91,
      0.91,
      0.92,
      1
     ],
     "dialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "activedialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "fgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activefgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "needlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ],
     "activeneedlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-27",
     "maxclass": "live.dial",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "patching_rect": [
      210,
      360,
      44,
      54
     ],
     "presentation": 1,
     "presentation_rect": [
      300,
      108,
      44,
      54
     ],
     "parameter_enable": 1,
     "varname": "Start",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Start",
       "parameter_shortname": "Start",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 10000.0,
       "parameter_initial": [
        0.0
       ],
       "parameter_initial_enable": 1,
       "parameter_unitstyle": 2
      }
     },
     "showname": 1,
     "shownumber": 1,
     "fontsize": 9.0,
     "textcolor": [
      0.91,
      0.91,
      0.92,
      1
     ],
     "dialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "activedialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "fgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activefgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "needlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ],
     "activeneedlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-28",
     "maxclass": "live.dial",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "patching_rect": [
      210,
      394,
      44,
      54
     ],
     "presentation": 1,
     "presentation_rect": [
      435,
      108,
      44,
      54
     ],
     "parameter_enable": 1,
     "varname": "Fade In",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Fade In",
       "parameter_shortname": "Fade In",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 2000.0,
       "parameter_initial": [
        0.0
       ],
       "parameter_initial_enable": 1,
       "parameter_unitstyle": 2,
       "parameter_exponent": 2.0
      }
     },
     "showname": 1,
     "shownumber": 1,
     "fontsize": 9.0,
     "textcolor": [
      0.91,
      0.91,
      0.92,
      1
     ],
     "dialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "activedialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "fgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activefgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "needlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ],
     "activeneedlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-29",
     "maxclass": "live.dial",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "patching_rect": [
      210,
      428,
      44,
      54
     ],
     "presentation": 1,
     "presentation_rect": [
      480,
      108,
      44,
      54
     ],
     "parameter_enable": 1,
     "varname": "Fade Out",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Fade Out",
       "parameter_shortname": "Fade Out",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 10000.0,
       "parameter_initial": [
        0.0
       ],
       "parameter_initial_enable": 1,
       "parameter_unitstyle": 2,
       "parameter_exponent": 3.0
      }
     },
     "showname": 1,
     "shownumber": 1,
     "fontsize": 9.0,
     "textcolor": [
      0.91,
      0.91,
      0.92,
      1
     ],
     "dialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "activedialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "fgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activefgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "needlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ],
     "activeneedlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-30",
     "maxclass": "live.dial",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "patching_rect": [
      210,
      462,
      44,
      54
     ],
     "presentation": 1,
     "presentation_rect": [
      525,
      108,
      44,
      54
     ],
     "parameter_enable": 1,
     "varname": "Gain",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Gain",
       "parameter_shortname": "Gain",
       "parameter_type": 0,
       "parameter_mmin": -24.0,
       "parameter_mmax": 12.0,
       "parameter_initial": [
        0.0
       ],
       "parameter_initial_enable": 1,
       "parameter_unitstyle": 4
      }
     },
     "showname": 1,
     "shownumber": 1,
     "fontsize": 9.0,
     "textcolor": [
      0.91,
      0.91,
      0.92,
      1
     ],
     "dialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "activedialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "fgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activefgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "needlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ],
     "activeneedlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-31",
     "maxclass": "live.tab",
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "",
      "",
      "float"
     ],
     "patching_rect": [
      400,
      20,
      100,
      16
     ],
     "parameter_enable": 1,
     "varname": "Engine",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Engine",
       "parameter_shortname": "Engine",
       "parameter_type": 2,
       "parameter_enum": [
        "Clips",
        "Follow",
        "Simpler"
       ],
       "parameter_mmax": 2,
       "parameter_initial": [
        0
       ],
       "parameter_initial_enable": 1
      }
     },
     "num_lines_patching": 1,
     "num_lines_presentation": 1,
     "fontsize": 9.0
    }
   },
   {
    "box": {
     "id": "obj-32",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      20,
      462,
      44,
      18
     ],
     "presentation": 1,
     "presentation_rect": [
      178,
      143,
      44,
      18
     ],
     "parameter_enable": 1,
     "varname": "Keys",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Keys",
       "parameter_shortname": "Keys",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_initial": [
        0
       ],
       "parameter_initial_enable": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "↑↓ Keys",
     "texton": "↑↓ Keys",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.075,
      0.078,
      0.086,
      1.0
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-33",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      400,
      54,
      36,
      16
     ],
     "parameter_enable": 1,
     "varname": "Auto",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Auto",
       "parameter_shortname": "Auto",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_initial": [
        0
       ],
       "parameter_initial_enable": 1
      }
     },
     "mode": 1,
     "text": "Auto",
     "texton": "Auto",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.075,
      0.078,
      0.086,
      1.0
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-34",
     "maxclass": "live.dial",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "patching_rect": [
      400,
      88,
      44,
      46
     ],
     "parameter_enable": 1,
     "varname": "Threshold",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Threshold",
       "parameter_shortname": "Thresh",
       "parameter_type": 0,
       "parameter_mmin": -60.0,
       "parameter_mmax": 0.0,
       "parameter_initial": [
        -24.0
       ],
       "parameter_initial_enable": 1,
       "parameter_unitstyle": 4
      }
     },
     "showname": 1,
     "shownumber": 1,
     "fontsize": 9.0,
     "textcolor": [
      0.91,
      0.91,
      0.92,
      1
     ],
     "dialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "activedialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "fgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activefgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "needlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ],
     "activeneedlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-35",
     "maxclass": "live.dial",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "patching_rect": [
      400,
      122,
      44,
      46
     ],
     "parameter_enable": 1,
     "varname": "Hold",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Hold",
       "parameter_shortname": "Hold",
       "parameter_type": 0,
       "parameter_mmin": 5.0,
       "parameter_mmax": 1000.0,
       "parameter_initial": [
        15.0
       ],
       "parameter_initial_enable": 1,
       "parameter_unitstyle": 2,
       "parameter_exponent": 2.0
      }
     },
     "showname": 1,
     "shownumber": 1,
     "fontsize": 9.0,
     "textcolor": [
      0.91,
      0.91,
      0.92,
      1
     ],
     "dialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "activedialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "fgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activefgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "needlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ],
     "activeneedlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-36",
     "maxclass": "live.dial",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "patching_rect": [
      400,
      156,
      44,
      46
     ],
     "parameter_enable": 1,
     "varname": "Release",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Release",
       "parameter_shortname": "Release",
       "parameter_type": 0,
       "parameter_mmin": 5.0,
       "parameter_mmax": 500.0,
       "parameter_initial": [
        40.0
       ],
       "parameter_initial_enable": 1,
       "parameter_unitstyle": 2,
       "parameter_exponent": 2.0
      }
     },
     "showname": 1,
     "shownumber": 1,
     "fontsize": 9.0,
     "textcolor": [
      0.91,
      0.91,
      0.92,
      1
     ],
     "dialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "activedialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "fgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activefgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "needlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ],
     "activeneedlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-37",
     "maxclass": "live.dial",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "patching_rect": [
      210,
      496,
      44,
      54
     ],
     "presentation": 1,
     "presentation_rect": [
      570,
      108,
      44,
      54
     ],
     "parameter_enable": 1,
     "varname": "Dry",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Dry",
       "parameter_shortname": "Mix",
       "parameter_type": 0,
       "parameter_mmin": -70.0,
       "parameter_mmax": 0.0,
       "parameter_initial": [
        -70.0
       ],
       "parameter_initial_enable": 1,
       "parameter_unitstyle": 4
      }
     },
     "showname": 1,
     "shownumber": 1,
     "fontsize": 9.0,
     "textcolor": [
      0.91,
      0.91,
      0.92,
      1
     ],
     "dialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "activedialcolor": [
      0.55,
      0.56,
      0.61,
      1
     ],
     "fgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activefgdialcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "needlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ],
     "activeneedlecolor": [
      0.95,
      0.95,
      0.96,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-38",
     "maxclass": "live.meter~",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      "list"
     ],
     "patching_rect": [
      400,
      190,
      6,
      42
     ]
    }
   },
   {
    "box": {
     "id": "obj-39",
     "maxclass": "live.button",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      "bang"
     ],
     "patching_rect": [
      400,
      224,
      14,
      14
     ],
     "parameter_enable": 1,
     "varname": "Hit",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Hit",
       "parameter_shortname": "Hit",
       "parameter_type": 0,
       "parameter_invisible": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1
      }
     }
    }
   },
   {
    "box": {
     "id": "obj-40",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      400,
      258,
      58,
      16
     ],
     "presentation": 1,
     "presentation_rect": [
      846,
      9,
      58,
      16
     ],
     "text": "0 hits",
     "fontsize": 10.0,
     "textcolor": [
      0.91,
      0.91,
      0.918,
      1.0
     ],
     "textjustification": 2,
     "fontface": 1
    }
   },
   {
    "box": {
     "id": "obj-41",
     "maxclass": "live.tab",
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "",
      "",
      "float"
     ],
     "patching_rect": [
      400,
      292,
      126,
      18
     ],
     "presentation": 1,
     "presentation_rect": [
      718,
      8,
      126,
      18
     ],
     "parameter_enable": 1,
     "varname": "Scope",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Scope",
       "parameter_shortname": "Scope",
       "parameter_type": 2,
       "parameter_enum": [
        "Loop",
        "Sample",
        "Track"
       ],
       "parameter_mmax": 2,
       "parameter_initial": [
        0
       ],
       "parameter_initial_enable": 1
      }
     },
     "num_lines_patching": 1,
     "num_lines_presentation": 1,
     "fontsize": 9.0
    }
   },
   {
    "box": {
     "id": "obj-42",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      400,
      326,
      20,
      18
     ],
     "presentation": 1,
     "presentation_rect": [
      808,
      32,
      20,
      18
     ],
     "parameter_enable": 1,
     "varname": "Refresh",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Refresh",
       "parameter_shortname": "Refresh",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "⟳",
     "texton": "⟳",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-43",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      400,
      360,
      86,
      18
     ],
     "presentation": 1,
     "presentation_rect": [
      718,
      32,
      86,
      18
     ],
     "parameter_enable": 1,
     "varname": "Match Vol",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Match Vol",
       "parameter_shortname": "Match Vol",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_initial": [
        0
       ],
       "parameter_initial_enable": 1
      }
     },
     "mode": 1,
     "text": "Match Vol",
     "texton": "Match Vol",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.075,
      0.078,
      0.086,
      1.0
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-44",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      400,
      394,
      72,
      14
     ],
     "presentation": 1,
     "presentation_rect": [
      832,
      34,
      72,
      14
     ],
     "text": "",
     "fontsize": 9.0,
     "textcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "textjustification": 2
    }
   },
   {
    "box": {
     "id": "obj-45",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      400,
      428,
      34,
      34
     ],
     "presentation": 1,
     "presentation_rect": [
      718,
      58,
      34,
      34
     ],
     "parameter_enable": 1,
     "varname": "Audition",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Audition",
       "parameter_shortname": "Audition",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "▶",
     "texton": "▶",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-46",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      400,
      462,
      84,
      34
     ],
     "presentation": 1,
     "presentation_rect": [
      756,
      58,
      84,
      34
     ],
     "parameter_enable": 1,
     "varname": "A/B",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "A/B",
       "parameter_shortname": "A/B",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_initial": [
        0
       ],
       "parameter_initial_enable": 1
      }
     },
     "mode": 1,
     "text": "B · NEW",
     "texton": "A · ORIGINAL",
     "fontsize": 10.0,
     "activebgcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activetextcolor": [
      0.075,
      0.078,
      0.086,
      1.0
     ],
     "activebgoncolor": [
      0.3,
      0.31,
      0.34,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-47",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      400,
      496,
      60,
      34
     ],
     "presentation": 1,
     "presentation_rect": [
      844,
      58,
      60,
      34
     ],
     "parameter_enable": 1,
     "varname": "Revert",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Revert",
       "parameter_shortname": "Revert",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "Revert",
     "texton": "Revert",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-48",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      400,
      530,
      91,
      36
     ],
     "presentation": 1,
     "presentation_rect": [
      718,
      98,
      91,
      36
     ],
     "parameter_enable": 1,
     "varname": "Replace",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Replace",
       "parameter_shortname": "Replace",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "REPLACE",
     "texton": "REPLACE",
     "fontsize": 10.0,
     "fontface": 1,
     "activebgcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activebgoncolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activetextcolor": [
      0.075,
      0.078,
      0.086,
      1.0
     ],
     "activetextoncolor": [
      0.075,
      0.078,
      0.086,
      1.0
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-49",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      400,
      564,
      91,
      36
     ],
     "presentation": 1,
     "presentation_rect": [
      813,
      98,
      91,
      36
     ],
     "parameter_enable": 1,
     "varname": "Render",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Render",
       "parameter_shortname": "Render",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "RENDER",
     "texton": "RENDER",
     "fontsize": 10.0,
     "fontface": 1,
     "activebgcolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activebgoncolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activetextcolor": [
      0.075,
      0.078,
      0.086,
      1.0
     ],
     "activetextoncolor": [
      0.075,
      0.078,
      0.086,
      1.0
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-50",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      400,
      598,
      28,
      20
     ],
     "presentation": 1,
     "presentation_rect": [
      718,
      140,
      28,
      20
     ],
     "parameter_enable": 1,
     "varname": "Undo",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Undo",
       "parameter_shortname": "Undo",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "↶",
     "texton": "↶",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-51",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      400,
      632,
      28,
      20
     ],
     "presentation": 1,
     "presentation_rect": [
      750,
      140,
      28,
      20
     ],
     "parameter_enable": 1,
     "varname": "Redo",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Redo",
       "parameter_shortname": "Redo",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "↷",
     "texton": "↷",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-52",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      400,
      666,
      124,
      24
     ],
     "presentation": 1,
     "presentation_rect": [
      782,
      138,
      124,
      24
     ],
     "text": "Load a folder to start",
     "fontsize": 8.5,
     "textcolor": [
      0.541,
      0.553,
      0.576,
      1.0
     ],
     "textjustification": 0
    }
   },
   {
    "box": {
     "id": "obj-53",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      400,
      700,
      66,
      15
     ],
     "parameter_enable": 1,
     "varname": "Key Follow",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Key Follow",
       "parameter_shortname": "Key Follow",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_initial": [
        0
       ],
       "parameter_initial_enable": 1
      }
     },
     "mode": 1,
     "text": "Key Follow",
     "texton": "Key Follow",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.961,
      0.647,
      0.141,
      1.0
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.075,
      0.078,
      0.086,
      1.0
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-54",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      400,
      734,
      38,
      15
     ],
     "parameter_enable": 1,
     "varname": "Preset Save",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Preset Save",
       "parameter_shortname": "Preset Save",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "Save",
     "texton": "Save",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-55",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      400,
      768,
      38,
      15
     ],
     "parameter_enable": 1,
     "varname": "Preset Load",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Preset Load",
       "parameter_shortname": "Preset Load",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_invisible": 2
      }
     },
     "mode": 1,
     "text": "Load",
     "texton": "Load",
     "fontsize": 10.0,
     "activebgcolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activebgoncolor": [
      0.2,
      0.21,
      0.235,
      1
     ],
     "activetextcolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "activetextoncolor": [
      0.93,
      0.93,
      0.94,
      1
     ],
     "bordercolor": [
      0.34,
      0.35,
      0.39,
      1
     ]
    }
   },
   {
    "box": {
     "id": "obj-56",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      400,
      802,
      94,
      14
     ],
     "text": "",
     "fontsize": 8.5,
     "textcolor": [
      0.4,
      0.41,
      0.43,
      1.0
     ],
     "textjustification": 0
    }
   },
   {
    "box": {
     "id": "obj-58",
     "maxclass": "jsui",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      210,
      530,
      90,
      164
     ],
     "presentation": 1,
     "presentation_rect": [
      618,
      2,
      90,
      164
     ],
     "filename": "lssTools.js",
     "jsuitype": "js",
     "varname": "tools"
    }
   },
   {
    "box": {
     "id": "obj-59",
     "maxclass": "newobj",
     "text": "plugin~ 1 2",
     "numinlets": 2,
     "numoutlets": 2,
     "outlettype": [
      "signal",
      "signal"
     ],
     "patching_rect": [
      590,
      20,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-60",
     "maxclass": "newobj",
     "text": "gen~",
     "numinlets": 3,
     "numoutlets": 6,
     "outlettype": [
      "signal",
      "signal",
      "signal",
      "signal",
      "signal",
      "signal"
     ],
     "patching_rect": [
      590,
      54,
      60,
      22
     ],
     "patcher": {
      "fileversion": 1,
      "appversion": {
       "major": 8,
       "minor": 5,
       "revision": 5,
       "architecture": "x64",
       "modernui": 1
      },
      "classnamespace": "dsp.gen",
      "rect": [
       100,
       100,
       740,
       560
      ],
      "boxes": [
       {
        "box": {
         "id": "g-in1",
         "maxclass": "newobj",
         "text": "in 1",
         "numinlets": 0,
         "numoutlets": 1,
         "outlettype": [
          ""
         ],
         "patching_rect": [
          20,
          20,
          30,
          22
         ]
        }
       },
       {
        "box": {
         "id": "g-in2",
         "maxclass": "newobj",
         "text": "in 2",
         "numinlets": 0,
         "numoutlets": 1,
         "outlettype": [
          ""
         ],
         "patching_rect": [
          120,
          20,
          30,
          22
         ]
        }
       },
       {
        "box": {
         "id": "g-in3",
         "maxclass": "newobj",
         "text": "in 3",
         "numinlets": 0,
         "numoutlets": 1,
         "outlettype": [
          ""
         ],
         "patching_rect": [
          220,
          20,
          30,
          22
         ]
        }
       },
       {
        "box": {
         "id": "g-code",
         "maxclass": "codebox",
         "code": "// lss_engine — Live Sample Swapper · motore audio sample-accurate (gen~)\n//\n// in1/in2 = segnale dry (L/R) · in3 = plugphasor~ (oggetto Max per Live\n//           dedicato: segnale di fase del beat, 0..1, sample-accurate,\n//           generato direttamente dall'host - zero signal se il trasporto\n//           e' fermo). Tentativi precedenti (phasor~ @lock con ticks o\n//           notevalue, plugsync~, un contatore libero riallineato da polling\n//           o da observer LiveAPI) sono tutti falliti perche' dipendevano da\n//           un meccanismo a messaggi (troppo raro o dal thread sbagliato)\n//           per l'avanzamento sample-per-sample: qui invece l'avanzamento\n//           e' il segnale stesso, nessun messaggio necessario. Si contano i\n//           giri di fase (wrap) per ottenere il beat assoluto; l'ancora (a\n//           quale beat intero siamo) arriva da songtime (LiveAPI, via\n//           observer in lss.js - lento/saltuario) ma solo per correggere un\n//           disaccordo grande (salto vero: play/loop/locate), mai per\n//           l'avanzamento normale.\n// out1/out2 = wet (candidato) · out3 = inviluppo detector (meter) · out4 = impulso trigger\n// out5 = guadagno di Match Vol (lineare) · Gain e' un trim applicato dopo il match\n// out6 = posizione (ms nel file sorgente) della voce piu' recente, -1 se nessuna attiva:\n//        per disegnare la lineetta di riproduzione sulla waveform (come Simpler)\n//\n// Trigger e playback vivono nello stesso campione: nessun salto scheduler,\n// nessun ritardo di vettore. Il candidato parte esattamente dove parte la clip.\n//\n// mode 0 = CLIPS  : posizioni delle clip in arrangement (buffer hits mono interleaved: beat, durata ms, semitoni, ...)\n//                   i semitoni = transpose della clip originale + Key Follow\n// mode 1 = FOLLOW : rileva l'ATTACCO (onset) confrontando un inviluppo veloce con uno piu'\n//                   lento, non il livello assoluto: riconosce colpi ravvicinati (16esimi, 32esimi)\n//                   anche sopra un suono sostenuto che non ha il tempo di scendere tra un colpo e l'altro\n\nBuffer bufA(\"lssA\");\nBuffer bufB(\"lssB\");\nBuffer hits(\"lssHits\");\nData vs(4, 12);\n\nParam mode(0);\nParam thresh(0.1);\nParam hyst(0.5);\nParam hold(60);\nParam release(60);\nParam songtime(0);\nParam playing(0);\nParam nhits(0);\nParam loopon(0);\nParam loopstart(0);\nParam looplen(0);\nParam hitsid(0);\nParam tempo(120);\nParam active(0);\nParam ready(0);\nParam killid(0);\nParam audid(0);\nParam pstart(0);\nParam ppitch(1);\nParam psrca(44100);\nParam psrcb(44100);\nParam plen(-1);\nParam pfi(0.5);\nParam pfo(0);\nParam pgain(1);\nParam match(0);\nParam automatch(0);\n\nHistory fastenv(0);\nHistory slowenv(0);\nHistory holdc(0);\nHistory relarmed(1);\nHistory lastkill(0);\nHistory lastaud(0);\nHistory lasthits(0);\nHistory prevbeat(-1);\nHistory nexthit(0);\nHistory trigc(0);\nHistory beatint(0);\nHistory prevphase(-1);\nHistory lastsong(-1);\nHistory woff(0);\nHistory since(0);\nHistory leadslot(-1);\nHistory rmsd(0);\nHistory rmsw(0);\nHistory autog(1);\n\nsr = samplerate;\ntrig = 0;\ntriglen = -1;\ntrigsemi = 0;\nrel = 0;\n\n// ---------------------------------------------------------------- FOLLOW (onset detector)\n// fast ~2 ms: segue l'attacco quasi subito. slow ~120 ms: riferimento \"di fondo\",\n// derivato dal segnale grezzo x (non da fast), cosi' non sale insieme all'attacco\n// stesso. Un nuovo colpo fa salire fast ben sopra slow anche in legato, senza\n// silenzio tra le note (es. accordi in sedicesimi): e' questo salto, non il\n// livello assoluto, a far scattare il trigger. Dopo ogni trigger \"slow\" viene\n// riallineato a x, cosi' la stessa nota non ritriggera finche' non arriva\n// davvero un nuovo colpo. Hold resta l'intervallo minimo tra due colpi.\nx = abs((in1 + in2) * 0.5);\nfa = exp(-1 / (2 * sr * 0.001));\nsa = exp(-1 / (120 * sr * 0.001));\nfast = x > fastenv ? x : fastenv * fa;\nslow = x > slowenv ? slowenv + (x - slowenv) * (1 - sa) : slowenv * sa;\nfastenv = fast;\nef = fast;\nhc = max(holdc - 1, 0);\nra = relarmed;\nif (mode > 0.5 && mode < 1.5) {\n    if (hc <= 0 && fast > thresh && fast > slow * 1.3 + 0.01) {\n        trig = 1;\n        hc = max(hold, 5) * sr * 0.001;\n        slow = x * 0.9;\n        ra = 0;                   // nuovo colpo: non ancora rilasciato\n    } else if (fast > thresh) {\n        ra = 0;                   // suono chiaramente presente: non ancora rilasciato\n    } else if (ra < 0.5 && fast < thresh * hyst) {\n        rel = 1;\n        ra = 1;                   // rilascio rilevato una volta sola, finche' il suono non torna\n    }\n}\nslowenv = slow;\nrelarmed = ra;\nholdc = hc;\n\n// ---------------------------------------------------------------- CLIPS\n// fase di plugphasor~ (0..1 per beat) + conteggio dei wrap = beat assoluto,\n// sample-accurate e continuo per costruzione (il segnale stesso e' gia'\n// agganciato all'host, non serve \"proiettare in avanti\" la progressione\n// normale come nei tentativi precedenti). songtime resta solo l'ancora per\n// sapere A QUALE beat intero siamo, corretta solo su un disaccordo grande.\nph = in3;\npp = prevphase;\nbi = beatint;\nif (pp >= 0 && ph < pp - 0.5) {\n    bi = bi + 1;   // la fase e' tornata vicino a 0: e' iniziato un nuovo beat\n}\nprevphase = ph;\n// il trasporto \"gira\" se la fase di plugphasor~ si muove: non ci si fida del Param playing\n// (l'observer is_playing puo' non aver mai scattato, e con inc=0 expected restava\n// fermo -> il beat veniva riancorato di continuo vicino a songtime: solo le prime hit)\ninc = ph != pp ? tempo / 60 / sr : 0;\nfresh = 0;\nif (songtime != lastsong) {\n    lastsong = songtime;\n    since = 0;\n    fresh = 1;\n} else {\n    since = since + 1;\n}\nexpected = songtime + since * inc;\nif (loopon > 0.5 && looplen > 0.01 && expected >= loopstart + looplen) {\n    expected = expected - looplen;\n}\n// riancora il beat intero SOLO nel campione in cui arriva un songtime nuovo: tra un\n// aggiornamento e l'altro l'avanzamento viene solo dalla fase di plugphasor~\ncur = bi + ph - woff;\n// fine loop: la fase di plugphasor~ prosegue (beat 4.0) mentre il brano torna a loopstart.\n// Si gira qui, sample-accurate, senza aspettare songtime.\nif (loopon > 0.5 && looplen > 0.01 && cur >= loopstart + looplen) {\n    woff = woff + looplen;\n    cur = bi + ph - woff;\n}\nif (fresh > 0.5 && ph > 0.02 && ph < 0.98 && abs(cur - expected) > 0.5) {\n    bi = round(expected - ph);\n    woff = 0;\n    cur = bi + ph;\n}\nbeatint = bi;\nbeat = cur;\n// trigger SENZA stato: una hit scatta nel campione in cui il beat la attraversa.\n// Su salto (wrap/locate/resync) la finestra e' di ~5 ms attorno al nuovo beat.\npb = prevbeat;\nif (beat < pb || beat - pb > 0.25 || pb < 0) {\n    pb = beat - 0.01;\n}\nn = nhits;\nif (hitsid != lasthits) {\n    lasthits = hitsid;\n    pb = beat - 0.01;\n}\nif (mode < 0.5) {\n    for (i = 0; i < n; i += 1) {\n        hh = peek(hits, i * 3, 0);\n        if (hh > pb && hh <= beat && (i == 0 || hh > 0)) {\n            trig = 1;\n            triglen = peek(hits, i * 3 + 1, 0);\n            trigsemi = peek(hits, i * 3 + 2, 0);\n        }\n    }\n}\nif (trig > 0.5) {\n    trigc = trigc + 1;\n}\nprevbeat = beat;\n\n// ---------------------------------------------------------------- audition\nif (audid != lastaud) {\n    lastaud = audid;\n    trig = 1;\n    triglen = -1;\n    trigsemi = 0;\n}\nif (ready < 0.5) {\n    trig = 0;\n}\n\n// ---------------------------------------------------------------- kill (cambio sample)\nkstep = 1 / (0.003 * sr);\nif (killid != lastkill) {\n    lastkill = killid;\n    for (i = 0; i < 4; i += 1) {\n        poke(vs, 1, i, 10);\n    }\n}\n\n// ---------------------------------------------------------------- release (MATCH in FOLLOW)\nif (rel > 0.5 && match > 0.5) {\n    for (i = 0; i < 4; i += 1) {\n        if (peek(vs, i, 0) > 0.5) {\n            tt = peek(vs, i, 1);\n            ll = peek(vs, i, 5);\n            ff = max(peek(vs, i, 7), max(release, 2) * 0.001 * sr);   // Release: dissolvenza dopo la fine della nota originale\n            poke(vs, min(ll, tt + ff), i, 5);\n            poke(vs, ff, i, 7);\n        }\n    }\n}\n\n// ---------------------------------------------------------------- nuova voce\nif (trig > 0.5) {\n    slot = -1;\n    oldest = 0;\n    oldage = -1;\n    for (i = 0; i < 4; i += 1) {\n        von = peek(vs, i, 0);\n        if (von < 0.5 && slot < 0) {\n            slot = i;\n        }\n        vage = peek(vs, i, 11);\n        if (von > 0.5 && vage > oldage) {\n            oldage = vage;\n            oldest = i;\n        }\n        // la nuova hit sostituisce la precedente (come nella traccia originale)\n        if (von > 0.5) {\n            poke(vs, 1, i, 10);\n        }\n    }\n    if (slot < 0) {\n        slot = oldest;\n    }\n    bsel = active > 0.5 ? 1 : 0;\n    srcsr = bsel > 0.5 ? psrcb : psrca;\n    frames = bsel > 0.5 ? dim(bufB) : dim(bufA);\n    vr = ppitch * pow(2, trigsemi / 12) * srcsr / sr;\n    st = pstart * srcsr * 0.001;\n    full = max(1, (frames - 1 - st) / vr);\n    vl = full;\n    if (match > 0.5 && triglen > 0) {\n        vl = min(full, triglen * sr * 0.001);\n    } else if (plen > 0) {\n        vl = min(full, plen * sr * 0.001);\n    }\n    vfi = min(max(pfi * sr * 0.001, 1), vl);\n    vfo = min(max(pfo * sr * 0.001, 0), vl - vfi);\n    poke(vs, 1, slot, 0);\n    poke(vs, 0, slot, 1);\n    poke(vs, bsel, slot, 2);\n    poke(vs, st, slot, 3);\n    poke(vs, vr, slot, 4);\n    poke(vs, vl, slot, 5);\n    poke(vs, vfi, slot, 6);\n    poke(vs, vfo, slot, 7);\n    poke(vs, pgain, slot, 8);\n    poke(vs, 1, slot, 9);\n    poke(vs, 0, slot, 10);\n    poke(vs, 0, slot, 11);\n    leadslot = slot;\n}\n\n// ---------------------------------------------------------------- render voci\nwl = 0;\nwr = 0;\nleadpos = -1;\nfor (i = 0; i < 4; i += 1) {\n    if (peek(vs, i, 0) > 0.5) {\n        tt = peek(vs, i, 1);\n        vb = peek(vs, i, 2);\n        st = peek(vs, i, 3);\n        vr = peek(vs, i, 4);\n        vl = peek(vs, i, 5);\n        vfi = peek(vs, i, 6);\n        vfo = peek(vs, i, 7);\n        vg = peek(vs, i, 8);\n        kg = peek(vs, i, 9);\n        kl = peek(vs, i, 10);\n        pos = st + tt * vr;\n        srcsr2 = vb < 0.5 ? psrca : psrcb;\n        if (i == leadslot) {\n            leadpos = pos / max(srcsr2, 1) * 1000;\n        }\n        sl = 0;\n        sr2 = 0;\n        nf = 0;\n        if (vb < 0.5) {\n            nf = dim(bufA);\n            sl = peek(bufA, pos, 0, interp=\"linear\");\n            sr2 = channels(bufA) > 1 ? peek(bufA, pos, 1, interp=\"linear\") : sl;\n        } else {\n            nf = dim(bufB);\n            sl = peek(bufB, pos, 0, interp=\"linear\");\n            sr2 = channels(bufB) > 1 ? peek(bufB, pos, 1, interp=\"linear\") : sl;\n        }\n        amp = 1;\n        if (tt < vfi) {\n            amp = tt / vfi;\n        }\n        remain = vl - tt;\n        if (vfo > 0 && remain < vfo) {\n            amp = amp * max(remain, 0) / vfo;\n        }\n        if (kl > 0.5) {\n            kg = kg - kstep;\n            poke(vs, kg, i, 9);\n        }\n        g = amp * max(kg, 0);\n        wl += sl * g;\n        wr += sr2 * g;\n        if (tt >= vl || kg <= 0 || pos >= nf - 1) {\n            poke(vs, 0, i, 0);\n        } else {\n            poke(vs, tt + 1, i, 1);\n            poke(vs, peek(vs, i, 11) + 1, i, 11);\n        }\n    }\n}\n\n// ---------------------------------------------------------------- Match Vol\n// RMS \"mentre suona\" (gate a -60 dB) dell'originale e del candidato grezzo;\n// il guadagno insegue il rapporto in ~1 s ed e' limitato a ±24 dB.\nra = exp(-1 / (0.4 * sr));\npd = (in1 * in1 + in2 * in2) * 0.5;\npw = (wl * wl + wr * wr) * 0.5;\nmd = rmsd;\nmw = rmsw;\nif (pd > 0.000001) {\n    md = md * ra + pd * (1 - ra);\n}\nif (pw > 0.000001) {\n    mw = mw * ra + pw * (1 - ra);\n}\nrmsd = md;\nrmsw = mw;\nag = autog;\nif (automatch > 0.5 && md > 0.000001 && mw > 0.000001) {\n    tgt = min(max(sqrt(md / mw), 0.063), 15.85);\n    ag = ag + (tgt - ag) * (1 - exp(-1 / (0.5 * sr)));\n} else if (automatch < 0.5) {\n    ag = 1;\n}\nautog = ag;\n\nout1 = wl * ag * pgain;\nout2 = wr * ag * pgain;\nout3 = ef;\nout4 = trig;\nout5 = ag;\nout6 = leadpos;\n",
         "fontface": 0,
         "fontname": "<Monospaced>",
         "fontsize": 11.0,
         "numinlets": 3,
         "numoutlets": 6,
         "outlettype": [
          "",
          "",
          "",
          "",
          "",
          "",
          ""
         ],
         "patching_rect": [
          20,
          60,
          700,
          440
         ]
        }
       },
       {
        "box": {
         "id": "g-out1",
         "maxclass": "newobj",
         "text": "out 1",
         "numinlets": 1,
         "numoutlets": 0,
         "patching_rect": [
          20,
          520,
          35,
          22
         ]
        }
       },
       {
        "box": {
         "id": "g-out2",
         "maxclass": "newobj",
         "text": "out 2",
         "numinlets": 1,
         "numoutlets": 0,
         "patching_rect": [
          170,
          520,
          35,
          22
         ]
        }
       },
       {
        "box": {
         "id": "g-out3",
         "maxclass": "newobj",
         "text": "out 3",
         "numinlets": 1,
         "numoutlets": 0,
         "patching_rect": [
          320,
          520,
          35,
          22
         ]
        }
       },
       {
        "box": {
         "id": "g-out4",
         "maxclass": "newobj",
         "text": "out 4",
         "numinlets": 1,
         "numoutlets": 0,
         "patching_rect": [
          470,
          520,
          35,
          22
         ]
        }
       },
       {
        "box": {
         "id": "g-out5",
         "maxclass": "newobj",
         "text": "out 5",
         "numinlets": 1,
         "numoutlets": 0,
         "patching_rect": [
          570,
          520,
          35,
          22
         ]
        }
       },
       {
        "box": {
         "id": "g-out6",
         "maxclass": "newobj",
         "text": "out 6",
         "numinlets": 1,
         "numoutlets": 0,
         "patching_rect": [
          670,
          520,
          35,
          22
         ]
        }
       }
      ],
      "lines": [
       {
        "patchline": {
         "source": [
          "g-in1",
          0
         ],
         "destination": [
          "g-code",
          0
         ]
        }
       },
       {
        "patchline": {
         "source": [
          "g-in2",
          0
         ],
         "destination": [
          "g-code",
          1
         ]
        }
       },
       {
        "patchline": {
         "source": [
          "g-in3",
          0
         ],
         "destination": [
          "g-code",
          2
         ]
        }
       },
       {
        "patchline": {
         "source": [
          "g-code",
          0
         ],
         "destination": [
          "g-out1",
          0
         ]
        }
       },
       {
        "patchline": {
         "source": [
          "g-code",
          1
         ],
         "destination": [
          "g-out2",
          0
         ]
        }
       },
       {
        "patchline": {
         "source": [
          "g-code",
          2
         ],
         "destination": [
          "g-out3",
          0
         ]
        }
       },
       {
        "patchline": {
         "source": [
          "g-code",
          3
         ],
         "destination": [
          "g-out4",
          0
         ]
        }
       },
       {
        "patchline": {
         "source": [
          "g-code",
          4
         ],
         "destination": [
          "g-out5",
          0
         ]
        }
       },
       {
        "patchline": {
         "source": [
          "g-code",
          5
         ],
         "destination": [
          "g-out6",
          0
         ]
        }
       }
      ]
     }
    }
   },
   {
    "box": {
     "id": "obj-61",
     "maxclass": "newobj",
     "text": "plugphasor~",
     "numinlets": 0,
     "numoutlets": 1,
     "outlettype": [
      "signal"
     ],
     "patching_rect": [
      590,
      88,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-62",
     "maxclass": "newobj",
     "text": "*~ 1.",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "signal"
     ],
     "patching_rect": [
      780,
      20,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-63",
     "maxclass": "newobj",
     "text": "*~ 1.",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "signal"
     ],
     "patching_rect": [
      780,
      54,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-64",
     "maxclass": "newobj",
     "text": "*~ 0.",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "signal"
     ],
     "patching_rect": [
      780,
      88,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-65",
     "maxclass": "newobj",
     "text": "*~ 0.",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "signal"
     ],
     "patching_rect": [
      780,
      122,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-66",
     "maxclass": "newobj",
     "text": "+~",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "signal"
     ],
     "patching_rect": [
      780,
      156,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-67",
     "maxclass": "newobj",
     "text": "+~",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "signal"
     ],
     "patching_rect": [
      780,
      190,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-68",
     "maxclass": "newobj",
     "text": "plugout~ 1 2",
     "numinlets": 2,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      780,
      224,
      94,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-69",
     "maxclass": "newobj",
     "text": "line~ 1.",
     "numinlets": 2,
     "numoutlets": 2,
     "outlettype": [
      "signal",
      "bang"
     ],
     "patching_rect": [
      970,
      20,
      66,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-70",
     "maxclass": "newobj",
     "text": "line~ 0.",
     "numinlets": 2,
     "numoutlets": 2,
     "outlettype": [
      "signal",
      "bang"
     ],
     "patching_rect": [
      970,
      54,
      66,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-71",
     "maxclass": "message",
     "text": "$1 15",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      970,
      88,
      47,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-72",
     "maxclass": "message",
     "text": "$1 15",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      970,
      122,
      47,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-73",
     "maxclass": "newobj",
     "text": "route dry wet",
     "numinlets": 2,
     "numoutlets": 3,
     "outlettype": [
      "",
      "",
      ""
     ],
     "patching_rect": [
      970,
      156,
      101,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-74",
     "maxclass": "newobj",
     "text": "edge~",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "bang"
     ],
     "patching_rect": [
      590,
      122,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-75",
     "maxclass": "newobj",
     "text": "snapshot~ 150",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      590,
      156,
      101,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-76",
     "maxclass": "newobj",
     "text": "prepend autogain",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      590,
      190,
      122,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-77",
     "maxclass": "newobj",
     "text": "snapshot~ 40",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      590,
      224,
      94,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-78",
     "maxclass": "newobj",
     "text": "change",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      590,
      258,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-79",
     "maxclass": "newobj",
     "text": "prepend playpos",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      590,
      292,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-80",
     "maxclass": "newobj",
     "text": "buffer~ ---lssA",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "float",
      "bang"
     ],
     "patching_rect": [
      1160,
      20,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-81",
     "maxclass": "newobj",
     "text": "buffer~ ---lssB",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "float",
      "bang"
     ],
     "patching_rect": [
      1160,
      54,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-82",
     "maxclass": "newobj",
     "text": "buffer~ ---lssR",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "float",
      "bang"
     ],
     "patching_rect": [
      1160,
      88,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-83",
     "maxclass": "newobj",
     "text": "buffer~ ---lssHits",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "float",
      "bang"
     ],
     "patching_rect": [
      1160,
      122,
      136,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-84",
     "maxclass": "newobj",
     "text": "buffer~ ---lssP",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "float",
      "bang"
     ],
     "patching_rect": [
      1160,
      156,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-85",
     "maxclass": "newobj",
     "text": "buffer~ ---lssO",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "float",
      "bang"
     ],
     "patching_rect": [
      1160,
      190,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-86",
     "maxclass": "newobj",
     "text": "js lss.js",
     "numinlets": 1,
     "numoutlets": 7,
     "outlettype": [
      "",
      "",
      "",
      "",
      "",
      "",
      ""
     ],
     "patching_rect": [
      1350,
      20,
      73,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-87",
     "maxclass": "newobj",
     "text": "live.thisdevice",
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "bang",
      "int",
      "int"
     ],
     "patching_rect": [
      1160,
      224,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-88",
     "maxclass": "newobj",
     "text": "t b b",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      1160,
      258,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-89",
     "maxclass": "message",
     "text": "names ---lssA ---lssB ---lssR ---lssHits ---lssP ---lssO",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1160,
      292,
      404,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-90",
     "maxclass": "message",
     "text": "init",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1160,
      326,
      40,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-91",
     "maxclass": "newobj",
     "text": "pattr lss_state",
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "",
      "",
      ""
     ],
     "patching_rect": [
      1160,
      360,
      115,
      22
     ],
     "parameter_enable": 1,
     "varname": "lss_state",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "lss_state",
       "parameter_shortname": "lss_state",
       "parameter_type": 3,
       "parameter_invisible": 1
      }
     }
    }
   },
   {
    "box": {
     "id": "obj-92",
     "maxclass": "newobj",
     "text": "prepend restore",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1160,
      394,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-93",
     "maxclass": "newobj",
     "text": "opendialog fold",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "bang"
     ],
     "patching_rect": [
      20,
      496,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-94",
     "maxclass": "newobj",
     "text": "prepend folder",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      20,
      530,
      108,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-95",
     "maxclass": "newobj",
     "text": "t b",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      20,
      564,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-96",
     "maxclass": "newobj",
     "text": "prepend drop",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      20,
      598,
      94,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-97",
     "maxclass": "newobj",
     "text": "t b",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      20,
      632,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-98",
     "maxclass": "newobj",
     "text": "deferlow",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      20,
      666,
      66,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-99",
     "maxclass": "newobj",
     "text": "prepend search",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      20,
      700,
      108,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-100",
     "maxclass": "message",
     "text": "clearsearch",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      20,
      734,
      89,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-101",
     "maxclass": "message",
     "text": "parent",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      20,
      54,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-102",
     "maxclass": "message",
     "text": "prev",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      54,
      40,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-103",
     "maxclass": "message",
     "text": "next",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      88,
      40,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-104",
     "maxclass": "message",
     "text": "audition",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      122,
      68,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-105",
     "maxclass": "message",
     "text": "revert",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      156,
      54,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-106",
     "maxclass": "message",
     "text": "replace",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      190,
      61,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-107",
     "maxclass": "message",
     "text": "undo",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      224,
      40,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-108",
     "maxclass": "message",
     "text": "redo",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      258,
      40,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-109",
     "maxclass": "message",
     "text": "renderfile",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      292,
      82,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-110",
     "maxclass": "message",
     "text": "wavesizecycle",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      326,
      103,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-111",
     "maxclass": "message",
     "text": "refresh",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      360,
      61,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-112",
     "maxclass": "message",
     "text": "rescanindex",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      394,
      89,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-113",
     "maxclass": "newobj",
     "text": "p bigbrowser",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      20,
      768,
      94,
      22
     ],
     "patcher": {
      "fileversion": 1,
      "appversion": {
       "major": 8,
       "minor": 5,
       "revision": 5,
       "architecture": "x64",
       "modernui": 1
      },
      "classnamespace": "box",
      "rect": [
       100,
       60,
       780,
       640
      ],
      "openinpresentation": 1,
      "gridsize": [
       15.0,
       15.0
      ],
      "toolbarvisible": 0,
      "title": "CarbonSwapper Browser",
      "boxes": [
       {
        "box": {
         "id": "b-in",
         "maxclass": "inlet",
         "numinlets": 0,
         "numoutlets": 1,
         "outlettype": [
          ""
         ],
         "patching_rect": [
          10,
          10,
          30,
          30
         ]
        }
       },
       {
        "box": {
         "id": "b-r",
         "maxclass": "newobj",
         "text": "r ---biglist",
         "numinlets": 0,
         "numoutlets": 1,
         "outlettype": [
          ""
         ],
         "patching_rect": [
          60,
          10,
          80,
          22
         ]
        }
       },
       {
        "box": {
         "id": "b-list",
         "maxclass": "jsui",
         "numinlets": 1,
         "numoutlets": 1,
         "outlettype": [
          ""
         ],
         "filename": "lssList.js",
         "jsuitype": "js",
         "nofsaa": 0,
         "patching_rect": [
          60,
          50,
          400,
          300
         ],
         "presentation": 1,
         "presentation_rect": [
          0,
          0,
          780,
          640
         ]
        }
       },
       {
        "box": {
         "id": "b-s",
         "maxclass": "newobj",
         "text": "s ---bigout",
         "numinlets": 1,
         "numoutlets": 0,
         "patching_rect": [
          60,
          360,
          80,
          22
         ]
        }
       }
      ],
      "lines": [
       {
        "patchline": {
         "source": [
          "b-r",
          0
         ],
         "destination": [
          "b-list",
          0
         ]
        }
       },
       {
        "patchline": {
         "source": [
          "b-list",
          0
         ],
         "destination": [
          "b-s",
          0
         ]
        }
       }
      ]
     }
    }
   },
   {
    "box": {
     "id": "obj-114",
     "maxclass": "newobj",
     "text": "s ---biglist",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      20,
      802,
      94,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-115",
     "maxclass": "newobj",
     "text": "r ---bigout",
     "numinlets": 0,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      20,
      836,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-116",
     "maxclass": "message",
     "text": "open",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      20,
      870,
      40,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-117",
     "maxclass": "newobj",
     "text": "pcontrol",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      20,
      904,
      66,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-118",
     "maxclass": "newobj",
     "text": "prepend gain",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      428,
      94,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-119",
     "maxclass": "newobj",
     "text": "prepend pitch",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      462,
      101,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-120",
     "maxclass": "newobj",
     "text": "prepend dry",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      496,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-121",
     "maxclass": "newobj",
     "text": "prepend start",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      530,
      101,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-122",
     "maxclass": "newobj",
     "text": "prepend length",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      564,
      108,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-123",
     "maxclass": "newobj",
     "text": "prepend fadein",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      598,
      108,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-124",
     "maxclass": "newobj",
     "text": "prepend fade",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      632,
      94,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-125",
     "maxclass": "newobj",
     "text": "prepend lenmode",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      666,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-126",
     "maxclass": "newobj",
     "text": "prepend engine",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      700,
      108,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-127",
     "maxclass": "newobj",
     "text": "prepend scope",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      734,
      101,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-128",
     "maxclass": "newobj",
     "text": "prepend compare",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      768,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-129",
     "maxclass": "newobj",
     "text": "prepend autoplay",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      802,
      122,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-130",
     "maxclass": "newobj",
     "text": "prepend volmatch",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      836,
      122,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-131",
     "maxclass": "newobj",
     "text": "prepend keyfollow",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      870,
      129,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-132",
     "maxclass": "newobj",
     "text": "prepend favonly",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      904,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-133",
     "maxclass": "newobj",
     "text": "prepend overlay",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      938,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-134",
     "maxclass": "newobj",
     "text": "prepend wblur",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      972,
      101,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-135",
     "maxclass": "newobj",
     "text": "prepend wmix",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      1006,
      94,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-136",
     "maxclass": "newobj",
     "text": "prepend thresh",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      1040,
      108,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-137",
     "maxclass": "newobj",
     "text": "prepend hold",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      1074,
      94,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-138",
     "maxclass": "newobj",
     "text": "prepend release",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      1108,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-139",
     "maxclass": "newobj",
     "text": "t b",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      1142,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-140",
     "maxclass": "message",
     "text": "fav",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      1176,
      40,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-141",
     "maxclass": "newobj",
     "text": "savedialog",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      1210,
      80,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-142",
     "maxclass": "newobj",
     "text": "prepend presetsave",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      1244,
      136,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-143",
     "maxclass": "newobj",
     "text": "opendialog",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "bang"
     ],
     "patching_rect": [
      1540,
      1278,
      80,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-144",
     "maxclass": "newobj",
     "text": "prepend presetload",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1540,
      1312,
      136,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-145",
     "maxclass": "newobj",
     "text": "dbtoa",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      590,
      326,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-146",
     "maxclass": "newobj",
     "text": "prepend thresh",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      590,
      360,
      108,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-147",
     "maxclass": "newobj",
     "text": "prepend hold",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      590,
      394,
      94,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-148",
     "maxclass": "newobj",
     "text": "prepend release",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      590,
      428,
      115,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-149",
     "maxclass": "newobj",
     "text": "route index name path info status hits searchclear autogain dial_start dial_length dial_fadein dial_fade dial_lenmode dial_compare dial_fav range howto howtofile ablabel wavesizelabel wavesize ui",
     "numinlets": 2,
     "numoutlets": 23,
     "outlettype": [
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      ""
     ],
     "patching_rect": [
      1730,
      156,
      1375,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-150",
     "maxclass": "jsui",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      210,
      564,
      290,
      164
     ],
     "presentation": 1,
     "presentation_rect": [
      2,
      2,
      290,
      164
     ],
     "filename": "lssHowto.js",
     "jsuitype": "js",
     "varname": "howtoui",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "obj-151",
     "maxclass": "newobj",
     "text": "prepend file",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      190,
      94,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-152",
     "maxclass": "message",
     "text": "script show howtoui, script bringtofront howtoui",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      224,
      348,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-153",
     "maxclass": "message",
     "text": "script hide howtoui",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      258,
      145,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-154",
     "maxclass": "newobj",
     "text": "thispatcher",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      1730,
      292,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-155",
     "maxclass": "newobj",
     "text": "prepend set",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      326,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-156",
     "maxclass": "newobj",
     "text": "prepend set",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      360,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-157",
     "maxclass": "newobj",
     "text": "prepend set",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      394,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-158",
     "maxclass": "newobj",
     "text": "prepend set",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      428,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-159",
     "maxclass": "newobj",
     "text": "prepend set",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      462,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-160",
     "maxclass": "newobj",
     "text": "prepend set",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      496,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-161",
     "maxclass": "newobj",
     "text": "prepend set",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      530,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-162",
     "maxclass": "newobj",
     "text": "prepend set",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      564,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-163",
     "maxclass": "newobj",
     "text": "prepend set",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      598,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-164",
     "maxclass": "newobj",
     "text": "prepend set",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      632,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-165",
     "maxclass": "newobj",
     "text": "prepend set",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      666,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-166",
     "maxclass": "newobj",
     "text": "prepend set",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      700,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-167",
     "maxclass": "newobj",
     "text": "prepend set",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      734,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-168",
     "maxclass": "message",
     "text": "_parameter_range $1 $2",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      768,
      166,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-169",
     "maxclass": "message",
     "text": "_parameter_range $1 $2",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      802,
      166,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-170",
     "maxclass": "newobj",
     "text": "prepend set",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      836,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-171",
     "maxclass": "message",
     "text": "set $1 hits",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      870,
      89,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-172",
     "maxclass": "message",
     "text": "clear",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      904,
      47,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-173",
     "maxclass": "newobj",
     "text": "prepend text",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      938,
      94,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-174",
     "maxclass": "newobj",
     "text": "prepend text",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      972,
      94,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-175",
     "maxclass": "newobj",
     "text": "sel 0 1 2",
     "numinlets": 2,
     "numoutlets": 4,
     "outlettype": [
      "bang",
      "bang",
      "bang",
      ""
     ],
     "patching_rect": [
      1730,
      1006,
      73,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-176",
     "maxclass": "message",
     "text": "script show wave, script setattr wave presentation_rect 272 22 350 76",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      1040,
      495,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-177",
     "maxclass": "message",
     "text": "script show wave, script setattr wave presentation_rect 272 22 350 18",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      1074,
      495,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-178",
     "maxclass": "message",
     "text": "script hide wave",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1730,
      1108,
      124,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-179",
     "maxclass": "newobj",
     "text": "thispatcher",
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "patching_rect": [
      1730,
      1142,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-180",
     "maxclass": "newobj",
     "text": "route engine lenmode length start fadein fade gain pitch dry thresh hold release scope volmatch keyfollow autoplay overlay wblur wmix",
     "numinlets": 2,
     "numoutlets": 20,
     "outlettype": [
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      ""
     ],
     "patching_rect": [
      1730,
      1176,
      941,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-181",
     "maxclass": "newobj",
     "text": "s ---lss_name",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      1730,
      1210,
      101,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-182",
     "maxclass": "newobj",
     "text": "key",
     "numinlets": 0,
     "numoutlets": 4,
     "outlettype": [
      "int",
      "int",
      "int",
      "int"
     ],
     "patching_rect": [
      1920,
      20,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-183",
     "maxclass": "newobj",
     "text": "gate",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1920,
      54,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-184",
     "maxclass": "newobj",
     "text": "prepend key",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1920,
      88,
      87,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-185",
     "maxclass": "newobj",
     "text": "sel 1 0",
     "numinlets": 2,
     "numoutlets": 3,
     "outlettype": [
      "bang",
      "bang",
      ""
     ],
     "patching_rect": [
      1920,
      122,
      60,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-186",
     "maxclass": "message",
     "text": "open",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1920,
      156,
      40,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-187",
     "maxclass": "message",
     "text": "close",
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1920,
      190,
      47,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-188",
     "maxclass": "newobj",
     "text": "pcontrol",
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      1920,
      224,
      66,
      22
     ]
    }
   },
   {
    "box": {
     "id": "obj-189",
     "maxclass": "newobj",
     "text": "p lss_keys",
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "patching_rect": [
      1920,
      258,
      80,
      22
     ],
     "patcher": {
      "fileversion": 1,
      "appversion": {
       "major": 8,
       "minor": 5,
       "revision": 5,
       "architecture": "x64",
       "modernui": 1
      },
      "classnamespace": "box",
      "rect": [
       200,
       200,
       420,
       110
      ],
      "openinpresentation": 1,
      "title": "CarbonSwapper Keys",
      "bgcolor": [
       0.075,
       0.078,
       0.086,
       1.0
      ],
      "editing_bgcolor": [
       0.075,
       0.078,
       0.086,
       1.0
      ],
      "toolbarvisible": 0,
      "boxes": [
       {
        "box": {
         "id": "k-in",
         "maxclass": "inlet",
         "numinlets": 0,
         "numoutlets": 1,
         "outlettype": [
          ""
         ],
         "patching_rect": [
          20,
          10,
          30,
          30
         ]
        }
       },
       {
        "box": {
         "id": "k-lb",
         "maxclass": "newobj",
         "text": "loadbang",
         "numinlets": 1,
         "numoutlets": 1,
         "outlettype": [
          "bang"
         ],
         "patching_rect": [
          20,
          200,
          60,
          22
         ]
        }
       },
       {
        "box": {
         "id": "k-win",
         "maxclass": "message",
         "text": "window flags float, window flags nogrow, window flags nozoom, window size 200 200 620 310, window exec",
         "numinlets": 2,
         "numoutlets": 1,
         "outlettype": [
          ""
         ],
         "patching_rect": [
          20,
          230,
          520,
          22
         ]
        }
       },
       {
        "box": {
         "id": "k-tp",
         "maxclass": "newobj",
         "text": "thispatcher",
         "numinlets": 1,
         "numoutlets": 2,
         "outlettype": [
          "",
          ""
         ],
         "patching_rect": [
          20,
          260,
          80,
          22
         ]
        }
       },
       {
        "box": {
         "id": "k-r",
         "maxclass": "newobj",
         "text": "r ---lss_name",
         "numinlets": 0,
         "numoutlets": 1,
         "outlettype": [
          ""
         ],
         "patching_rect": [
          20,
          300,
          90,
          22
         ]
        }
       },
       {
        "box": {
         "id": "k-set",
         "maxclass": "newobj",
         "text": "prepend set",
         "numinlets": 1,
         "numoutlets": 1,
         "outlettype": [
          ""
         ],
         "patching_rect": [
          20,
          330,
          80,
          22
         ]
        }
       },
       {
        "box": {
         "id": "k-title",
         "maxclass": "comment",
         "text": "CARBONSWAPPER  ·  KEYS",
         "fontsize": 9.0,
         "fontface": 1,
         "textcolor": [
          0.961,
          0.647,
          0.141,
          1.0
         ],
         "numinlets": 1,
         "numoutlets": 0,
         "patching_rect": [
          200,
          20,
          220,
          18
         ],
         "presentation": 1,
         "presentation_rect": [
          16,
          12,
          300,
          16
         ]
        }
       },
       {
        "box": {
         "id": "k-name",
         "maxclass": "comment",
         "text": "No sample",
         "fontsize": 16.0,
         "fontface": 1,
         "textcolor": [
          0.91,
          0.91,
          0.918,
          1.0
         ],
         "numinlets": 1,
         "numoutlets": 0,
         "patching_rect": [
          200,
          50,
          300,
          24
         ],
         "presentation": 1,
         "presentation_rect": [
          16,
          32,
          390,
          24
         ]
        }
       },
       {
        "box": {
         "id": "k-help",
         "maxclass": "comment",
         "text": "↑ ↓  browse     →  open / audition     ←  up a folder     Space  A/B",
         "fontsize": 9.5,
         "textcolor": [
          0.541,
          0.553,
          0.576,
          1.0
         ],
         "numinlets": 1,
         "numoutlets": 0,
         "patching_rect": [
          200,
          90,
          380,
          18
         ],
         "presentation": 1,
         "presentation_rect": [
          16,
          70,
          400,
          16
         ]
        }
       }
      ],
      "lines": [
       {
        "patchline": {
         "source": [
          "k-lb",
          0
         ],
         "destination": [
          "k-win",
          0
         ]
        }
       },
       {
        "patchline": {
         "source": [
          "k-win",
          0
         ],
         "destination": [
          "k-tp",
          0
         ]
        }
       },
       {
        "patchline": {
         "source": [
          "k-r",
          0
         ],
         "destination": [
          "k-set",
          0
         ]
        }
       },
       {
        "patchline": {
         "source": [
          "k-set",
          0
         ],
         "destination": [
          "k-name",
          0
         ]
        }
       }
      ]
     }
    }
   }
  ],
  "lines": [
   {
    "patchline": {
     "source": [
      "obj-59",
      0
     ],
     "destination": [
      "obj-60",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-59",
      1
     ],
     "destination": [
      "obj-60",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-61",
      0
     ],
     "destination": [
      "obj-60",
      2
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-59",
      0
     ],
     "destination": [
      "obj-62",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-59",
      1
     ],
     "destination": [
      "obj-63",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-60",
      0
     ],
     "destination": [
      "obj-64",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-60",
      1
     ],
     "destination": [
      "obj-65",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-62",
      0
     ],
     "destination": [
      "obj-66",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-64",
      0
     ],
     "destination": [
      "obj-66",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-63",
      0
     ],
     "destination": [
      "obj-67",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-65",
      0
     ],
     "destination": [
      "obj-67",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-66",
      0
     ],
     "destination": [
      "obj-68",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-67",
      0
     ],
     "destination": [
      "obj-68",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-73",
      0
     ],
     "destination": [
      "obj-71",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-73",
      1
     ],
     "destination": [
      "obj-72",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-71",
      0
     ],
     "destination": [
      "obj-69",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-72",
      0
     ],
     "destination": [
      "obj-70",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-69",
      0
     ],
     "destination": [
      "obj-62",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-69",
      0
     ],
     "destination": [
      "obj-63",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-70",
      0
     ],
     "destination": [
      "obj-64",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-70",
      0
     ],
     "destination": [
      "obj-65",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-60",
      2
     ],
     "destination": [
      "obj-38",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-60",
      3
     ],
     "destination": [
      "obj-74",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-74",
      0
     ],
     "destination": [
      "obj-39",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-60",
      4
     ],
     "destination": [
      "obj-75",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-60",
      5
     ],
     "destination": [
      "obj-77",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-87",
      0
     ],
     "destination": [
      "obj-88",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-88",
      1
     ],
     "destination": [
      "obj-89",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-88",
      0
     ],
     "destination": [
      "obj-90",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-89",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-90",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-86",
      0
     ],
     "destination": [
      "obj-60",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-75",
      0
     ],
     "destination": [
      "obj-76",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-76",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-77",
      0
     ],
     "destination": [
      "obj-78",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-78",
      0
     ],
     "destination": [
      "obj-79",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-79",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-86",
      5
     ],
     "destination": [
      "obj-91",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-91",
      0
     ],
     "destination": [
      "obj-92",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-92",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-7",
      0
     ],
     "destination": [
      "obj-95",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-95",
      0
     ],
     "destination": [
      "obj-93",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-93",
      0
     ],
     "destination": [
      "obj-94",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-94",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-12",
      0
     ],
     "destination": [
      "obj-96",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-96",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-4",
      1
     ],
     "destination": [
      "obj-97",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-97",
      0
     ],
     "destination": [
      "obj-98",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-98",
      0
     ],
     "destination": [
      "obj-4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-4",
      0
     ],
     "destination": [
      "obj-99",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-99",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-6",
      0
     ],
     "destination": [
      "obj-100",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-100",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-8",
      0
     ],
     "destination": [
      "obj-101",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-101",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-10",
      0
     ],
     "destination": [
      "obj-102",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-102",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-11",
      0
     ],
     "destination": [
      "obj-103",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-103",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-45",
      0
     ],
     "destination": [
      "obj-104",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-104",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-47",
      0
     ],
     "destination": [
      "obj-105",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-105",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-48",
      0
     ],
     "destination": [
      "obj-106",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-106",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-50",
      0
     ],
     "destination": [
      "obj-107",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-107",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-51",
      0
     ],
     "destination": [
      "obj-108",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-108",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-49",
      0
     ],
     "destination": [
      "obj-109",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-109",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-23",
      0
     ],
     "destination": [
      "obj-110",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-110",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-42",
      0
     ],
     "destination": [
      "obj-111",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-111",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-14",
      0
     ],
     "destination": [
      "obj-112",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-112",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-9",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-86",
      2
     ],
     "destination": [
      "obj-114",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-115",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-15",
      0
     ],
     "destination": [
      "obj-116",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-116",
      0
     ],
     "destination": [
      "obj-117",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-117",
      0
     ],
     "destination": [
      "obj-113",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-24",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-58",
      0
     ],
     "destination": [
      "obj-24",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-86",
      2
     ],
     "destination": [
      "obj-9",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-86",
      6
     ],
     "destination": [
      "obj-24",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-86",
      4
     ],
     "destination": [
      "obj-73",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-30",
      0
     ],
     "destination": [
      "obj-118",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-118",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-26",
      0
     ],
     "destination": [
      "obj-119",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-119",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-37",
      0
     ],
     "destination": [
      "obj-120",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-120",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-27",
      0
     ],
     "destination": [
      "obj-121",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-121",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-25",
      0
     ],
     "destination": [
      "obj-122",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-122",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-28",
      0
     ],
     "destination": [
      "obj-123",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-123",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-29",
      0
     ],
     "destination": [
      "obj-124",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-124",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-18",
      0
     ],
     "destination": [
      "obj-125",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-125",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-31",
      0
     ],
     "destination": [
      "obj-126",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-126",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-41",
      0
     ],
     "destination": [
      "obj-127",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-127",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-46",
      0
     ],
     "destination": [
      "obj-128",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-128",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-33",
      0
     ],
     "destination": [
      "obj-129",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-129",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-43",
      0
     ],
     "destination": [
      "obj-130",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-130",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-53",
      0
     ],
     "destination": [
      "obj-131",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-131",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-5",
      0
     ],
     "destination": [
      "obj-132",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-132",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-20",
      0
     ],
     "destination": [
      "obj-133",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-133",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-21",
      0
     ],
     "destination": [
      "obj-134",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-134",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-22",
      0
     ],
     "destination": [
      "obj-135",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-135",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-34",
      0
     ],
     "destination": [
      "obj-136",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-136",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-35",
      0
     ],
     "destination": [
      "obj-137",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-137",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-36",
      0
     ],
     "destination": [
      "obj-138",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-138",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-13",
      0
     ],
     "destination": [
      "obj-139",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-139",
      0
     ],
     "destination": [
      "obj-140",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-140",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-54",
      0
     ],
     "destination": [
      "obj-141",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-141",
      0
     ],
     "destination": [
      "obj-142",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-142",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-55",
      0
     ],
     "destination": [
      "obj-143",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-143",
      0
     ],
     "destination": [
      "obj-144",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-144",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-34",
      0
     ],
     "destination": [
      "obj-145",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-145",
      0
     ],
     "destination": [
      "obj-146",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-146",
      0
     ],
     "destination": [
      "obj-60",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-35",
      0
     ],
     "destination": [
      "obj-147",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-147",
      0
     ],
     "destination": [
      "obj-60",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-36",
      0
     ],
     "destination": [
      "obj-148",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-148",
      0
     ],
     "destination": [
      "obj-60",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-86",
      3
     ],
     "destination": [
      "obj-149",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      17
     ],
     "destination": [
      "obj-151",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-151",
      0
     ],
     "destination": [
      "obj-150",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      16
     ],
     "destination": [
      "obj-152",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-152",
      0
     ],
     "destination": [
      "obj-154",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-150",
      0
     ],
     "destination": [
      "obj-153",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-153",
      0
     ],
     "destination": [
      "obj-154",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      0
     ],
     "destination": [
      "obj-155",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-155",
      0
     ],
     "destination": [
      "obj-16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      1
     ],
     "destination": [
      "obj-156",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-156",
      0
     ],
     "destination": [
      "obj-17",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      2
     ],
     "destination": [
      "obj-157",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-157",
      0
     ],
     "destination": [
      "obj-56",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      3
     ],
     "destination": [
      "obj-158",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-158",
      0
     ],
     "destination": [
      "obj-19",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      4
     ],
     "destination": [
      "obj-159",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-159",
      0
     ],
     "destination": [
      "obj-52",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      7
     ],
     "destination": [
      "obj-160",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-160",
      0
     ],
     "destination": [
      "obj-44",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      8
     ],
     "destination": [
      "obj-161",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-161",
      0
     ],
     "destination": [
      "obj-27",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      9
     ],
     "destination": [
      "obj-162",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-162",
      0
     ],
     "destination": [
      "obj-25",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      10
     ],
     "destination": [
      "obj-163",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-163",
      0
     ],
     "destination": [
      "obj-28",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      11
     ],
     "destination": [
      "obj-164",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-164",
      0
     ],
     "destination": [
      "obj-29",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      12
     ],
     "destination": [
      "obj-165",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-165",
      0
     ],
     "destination": [
      "obj-18",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      13
     ],
     "destination": [
      "obj-166",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-166",
      0
     ],
     "destination": [
      "obj-46",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      14
     ],
     "destination": [
      "obj-167",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-167",
      0
     ],
     "destination": [
      "obj-13",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      15
     ],
     "destination": [
      "obj-168",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-168",
      0
     ],
     "destination": [
      "obj-27",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      15
     ],
     "destination": [
      "obj-169",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-169",
      0
     ],
     "destination": [
      "obj-25",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      5
     ],
     "destination": [
      "obj-171",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-171",
      0
     ],
     "destination": [
      "obj-40",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      6
     ],
     "destination": [
      "obj-172",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-172",
      0
     ],
     "destination": [
      "obj-4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      18
     ],
     "destination": [
      "obj-173",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-173",
      0
     ],
     "destination": [
      "obj-46",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      19
     ],
     "destination": [
      "obj-174",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-174",
      0
     ],
     "destination": [
      "obj-23",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      20
     ],
     "destination": [
      "obj-175",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-175",
      0
     ],
     "destination": [
      "obj-176",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-175",
      1
     ],
     "destination": [
      "obj-177",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-175",
      2
     ],
     "destination": [
      "obj-178",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-176",
      0
     ],
     "destination": [
      "obj-179",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-177",
      0
     ],
     "destination": [
      "obj-179",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-178",
      0
     ],
     "destination": [
      "obj-179",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      21
     ],
     "destination": [
      "obj-180",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      0
     ],
     "destination": [
      "obj-31",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      1
     ],
     "destination": [
      "obj-18",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      2
     ],
     "destination": [
      "obj-25",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      3
     ],
     "destination": [
      "obj-27",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      4
     ],
     "destination": [
      "obj-28",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      5
     ],
     "destination": [
      "obj-29",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      6
     ],
     "destination": [
      "obj-30",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      7
     ],
     "destination": [
      "obj-26",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      8
     ],
     "destination": [
      "obj-37",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      9
     ],
     "destination": [
      "obj-34",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      10
     ],
     "destination": [
      "obj-35",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      11
     ],
     "destination": [
      "obj-36",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      12
     ],
     "destination": [
      "obj-41",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      13
     ],
     "destination": [
      "obj-43",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      14
     ],
     "destination": [
      "obj-53",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      15
     ],
     "destination": [
      "obj-33",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      16
     ],
     "destination": [
      "obj-20",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      17
     ],
     "destination": [
      "obj-21",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-180",
      18
     ],
     "destination": [
      "obj-22",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-149",
      1
     ],
     "destination": [
      "obj-181",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-32",
      0
     ],
     "destination": [
      "obj-183",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-182",
      0
     ],
     "destination": [
      "obj-183",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-183",
      0
     ],
     "destination": [
      "obj-184",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-184",
      0
     ],
     "destination": [
      "obj-86",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-32",
      0
     ],
     "destination": [
      "obj-185",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-185",
      0
     ],
     "destination": [
      "obj-186",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-185",
      1
     ],
     "destination": [
      "obj-187",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-186",
      0
     ],
     "destination": [
      "obj-188",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-187",
      0
     ],
     "destination": [
      "obj-188",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-188",
      0
     ],
     "destination": [
      "obj-189",
      0
     ]
    }
   }
  ],
  "dependency_cache": [
   {
    "name": "lss.js",
    "type": "TEXT",
    "implicit": 1
   },
   {
    "name": "lssList.js",
    "type": "TEXT",
    "implicit": 1
   },
   {
    "name": "lssWave.js",
    "type": "TEXT",
    "implicit": 1
   },
   {
    "name": "lssTools.js",
    "type": "TEXT",
    "implicit": 1
   },
   {
    "name": "lssHowto.js",
    "type": "TEXT",
    "implicit": 1
   }
  ],
  "autosave": 0
 }
}