/*******************************************************************************
 * FILENAME:
 *    W32_Resource.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the ID's for the resources in W32_Weld.rc.  It is included
 *    by the resource compiler as well so it can only have defines in it.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __W32_RESOURCE_H_
#define __W32_RESOURCE_H_

/***  HEADER FILES TO INCLUDE          ***/

/***  DEFINES                          ***/
#define IDI_WELD                            1

/* For labels and other things that we never need to find */
#define IDC_STATIC                          -1

/* The dialogs */
#define IDD_INPUT                           100
#define IDD_NEWDIFF                         101
#define IDD_NEWDIFF_FILE                    102
#define IDD_NEWDIFF_FOLDER                  103
#define IDD_NEWDIFF_VC                      104
#define IDD_PREFS                           105
#define IDD_PREFS_EDITOR                    106
#define IDD_PREFS_COMPARISON                107
#define IDD_PREFS_VC                        108
#define IDD_PREFS_FILTERS_FILE              109
#define IDD_PREFS_FILTERS_TEXT              110
#define IDD_PREFS_NEWVERSION                111
#define IDD_PATCH                           112
#define IDD_COMMIT                          113
#define IDD_NEWVERSION                      114
#define IDD_NEWDIFF_PATCH                   115

/* Input dialog */
#define IDC_INPUT_LABEL                     1000
#define IDC_INPUT_TEXT                      1001

/* New comparison dialog */
#define IDC_NEWDIFF_TABS                    1100
#define IDC_NEWDIFF_FILE0                   1101
#define IDC_NEWDIFF_FILE1                   1102
#define IDC_NEWDIFF_FILE2                   1103
#define IDC_NEWDIFF_FILE_LABEL1             1104
#define IDC_NEWDIFF_FILE_LABEL2             1105
#define IDC_NEWDIFF_FILE_BROWSE0            1106
#define IDC_NEWDIFF_FILE_BROWSE1            1107
#define IDC_NEWDIFF_FILE_BROWSE2            1108
#define IDC_NEWDIFF_FILE_3WAY               1109
#define IDC_NEWDIFF_FOLDER0                 1110
#define IDC_NEWDIFF_FOLDER1                 1111
#define IDC_NEWDIFF_FOLDER2                 1112
#define IDC_NEWDIFF_FOLDER_LABEL1           1113
#define IDC_NEWDIFF_FOLDER_LABEL2           1114
#define IDC_NEWDIFF_FOLDER_BROWSE0          1115
#define IDC_NEWDIFF_FOLDER_BROWSE1          1116
#define IDC_NEWDIFF_FOLDER_BROWSE2          1117
#define IDC_NEWDIFF_FOLDER_3WAY             1118
#define IDC_NEWDIFF_VC_FOLDER               1119
#define IDC_NEWDIFF_VC_BROWSE               1120
#define IDC_NEWDIFF_PATCH_FOLDER            1121
#define IDC_NEWDIFF_PATCH_FOLDER_BROWSE     1122
#define IDC_NEWDIFF_PATCH_FILE              1123
#define IDC_NEWDIFF_PATCH_FILE_BROWSE       1124

/* Preferences dialog */
#define IDC_PREFS_TABS                      1200
#define IDC_PREFS_SYSTEM_FONT               1201
#define IDC_PREFS_FONT                      1202
#define IDC_PREFS_FONT_SIZE_TEXT            1203
#define IDC_PREFS_FONT_SIZE                 1204
#define IDC_PREFS_TAB_WIDTH_TEXT            1205
#define IDC_PREFS_TAB_WIDTH                 1206
#define IDC_PREFS_INSERT_SPACES             1207
#define IDC_PREFS_LINE_NUMBERS              1208
#define IDC_PREFS_WHITESPACE                1209
#define IDC_PREFS_CURRENT_LINE              1210
#define IDC_PREFS_WRAP_LINES                1211
#define IDC_PREFS_OVERVIEW_MAP              1212
#define IDC_PREFS_SYSTEM_EDITOR             1213
#define IDC_PREFS_CUSTOM_EDITOR             1214
#define IDC_PREFS_BLANK_LINES               1215
#define IDC_PREFS_SHALLOW                   1216
#define IDC_PREFS_TIME_RESOLUTION           1217
#define IDC_PREFS_SYMLINKS                  1218
#define IDC_PREFS_FILTER_TEXT               1219
#define IDC_PREFS_SHOW_SIZE                 1220
#define IDC_PREFS_SHOW_TIME                 1221
#define IDC_PREFS_SHOW_PERMS                1222
#define IDC_PREFS_VERSION_ORDER             1223
#define IDC_PREFS_MERGE_ORDER               1224
#define IDC_PREFS_SHOW_MARGIN               1225
#define IDC_PREFS_MARGIN_TEXT               1226
#define IDC_PREFS_MARGIN                    1227
#define IDC_PREFS_BREAK_MESSAGE             1228
#define IDC_PREFS_FILE_FILTERS              1229
#define IDC_PREFS_FILE_FILTER_ADD           1230
#define IDC_PREFS_FILE_FILTER_REMOVE        1231
#define IDC_PREFS_TEXT_FILTERS              1232
#define IDC_PREFS_TEXT_FILTER_ADD           1233
#define IDC_PREFS_TEXT_FILTER_REMOVE        1234
#define IDC_PREFS_NEWVER_NEVER              1235
#define IDC_PREFS_NEWVER_STARTUP            1236
#define IDC_PREFS_NEWVER_DAILY              1237
#define IDC_PREFS_NEWVER_MONTHLY            1238
#define IDC_PREFS_NEWVER_YEARLY             1239
#define IDC_PREFS_NEWVER_CHECK_NOW          1240

/* Patch dialog */
#define IDC_PATCH_SIDE                      1300
#define IDC_PATCH_LEFT                      1301
#define IDC_PATCH_RIGHT                     1302
#define IDC_PATCH_REVERSE                   1303
#define IDC_PATCH_TEXT                      1304
#define IDC_PATCH_COPY                      1305
#define IDC_PATCH_SAVE                      1306

/* Commit dialog */
#define IDC_COMMIT_FILES_LABEL              1400
#define IDC_COMMIT_FILES                    1401
#define IDC_COMMIT_MESSAGE_LABEL            1402
#define IDC_COMMIT_MESSAGE                  1403
#define IDC_COMMIT_HISTORY_LABEL            1404
#define IDC_COMMIT_HISTORY                  1405

/* New version check dialog */
#define IDC_NEWVERSION_CONNECT              1500
#define IDC_NEWVERSION_READING              1501
#define IDC_NEWVERSION_CHECK                1502
#define IDC_NEWVERSION_RESULT               1503
#define IDC_NEWVERSION_DOWNLOAD             1504

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_RESOURCE_H_" */
