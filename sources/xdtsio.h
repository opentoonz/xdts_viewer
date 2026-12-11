#pragma once
#ifndef XDTSIO_H
#define XDTSIO_H

#include <QString>
#include <QList>
#include <QPair>
#include <QStringList>

#include <iostream>

class ToonzScene;
class TFilePath;
class TXsheet;
class TXshCellColumn;
class QJsonObject;

enum FieldId { CELL = 0, DIALOG = 3, CAMERAWORK = 5 };
// (*1) Field: Input location of each timesheet instruction.
// Fields are divided into cells, dialog, and camerawork.
// [FieldId]  [field name]  [details]
// 0          Cell          Field for cell numbers
// 3          Dialog        Field for speaker names and line timing
// 5          Camerawork    Field for camerawork instructions

enum FrameOptionId {
  FrameOption_None = 0,
  FrameOption_KeyFrame,
  FrameOption_ReferenceFrame
};

struct FrameData {
  QString frame;
  FrameOptionId option;
};

// "description": "Cut / scene information",
class XdtsHeader {
  //"description": "Cut No."
  //"pattern" : "\\d{1,4}"
  QString m_cut;
  //"description": "Scene No.",
  //"pattern" : "\\d{1,4}"
  QString m_scene;

  // "required": ["cut", "scene"]
public:
  void read(const QJsonObject& json);
  void write(QJsonObject& json) const;
  bool isEmpty() const { return m_cut.isEmpty() && m_scene.isEmpty(); }
};

//"description": "Frame instruction information",
class XdtsFrameDataItem {
  //"description": "Instruction type(*2)",
  //*2 Currently supports instructions with id=0 and id=1.
  enum DataId { Default = 0, CelMark = 1 } m_id;

  //"description": "Instruction value(*3)",
  QList<QString> m_values;
  // "minItems" : 1,
  //"required": ["id", "values"]

  //(*3) Values are different depending on the field type.
  // Values for each field are as follows.
  // [Field name: Cell]
  //  Enter the cell number string and special instruction string(*4)
  //  (value element numbers: 1)
  // [Field name: Dialog]
  //  In the dialog's first frame, enter the speaker name in the first
  //  element, and the dialog's string in the second element.
  //  When the line lasts for multiple frames, specify the character
  //  string "SYMBOL_HYPHEN" up to the end frame.
  //  (value element numbers: 1～2)
  // [Field name: Camerawork]
  //  In the camerawork's first frame, enter the camerawork instruction
  //  string When the camerawork lasts for multiple frames, specify the
  //  character string "SYMBOL_HYPHEN" up to the end frame.
  //  (value element numbers: 1)
  // [id=1]
  // [Field name: Cell]
  //  Enter the special instruction string(*5)
  //  (value element numbers: 1)

  //(*4) Special instruction character strings for id=0
  // [Character string]  [Instruction]           [Valid field]
  // SYMBOL_TICK_1       Inbetween symbol(○)     Cell
  // SYMBOL_TICK_2       Reverse sheet symbol(●) Cell
  // SYMBOL_NULL_CELL    Empty cell symbol(×)    Cell
  // SYMBOL_HYPHEN       Continue previous       All fields
  //                     field instruction

  //(*5) Special instruction character strings for id=1
  // [Character string]  [Instruction]                  [Valid field]
  // CEL_MARK_1          Key drawing mark(○)            Cell
  // CEL_MARK_2          Inbetween reference mark(△)    Cell

  //------------------
  // new parameter introduced in PONOC customized version
  QList<QString> m_options;
  // [Character string]     [Instruction]                  [Valid field]
  // OPTION_KEYFRAME        原画フレーム（番号を〇で囲む）     セル
  // OPTION_REFERENCEFRAME  作画参考フレーム（番号を△で囲む） セル
  // The official format now provides the same marks as id=1 instructions(*5).
  // The strings above are still accepted for files written by the customized
  // version, but they are translated when read (OPTION_KEYFRAME ->
  // CEL_MARK_1, OPTION_REFERENCEFRAME -> CEL_MARK_2), so m_options holds
  // CEL_MARK_x strings and the rest of the code only deals with the official
  // ones. (write() is not used by the viewer; it writes m_options as held.)
  // 公式フォーマットが同じ記号をid=1の指示(*5)として提供するようになった。
  // 上記の文字列は改変版が出力したファイルのために引き続き受け付けるが、
  // 読み込み時に読み替える（OPTION_KEYFRAME -> CEL_MARK_1、
  // OPTION_REFERENCEFRAME -> CEL_MARK_2）。そのためm_optionsにはCEL_MARK_x
  // が入り、以降のコードは公式の文字列だけを扱えばよい。
  // （write()はビューワでは使われない。m_optionsは保持している値のまま出力する）
  //------------------

  // TFrameId str2Fid(const QString&) const;
  // QString fid2Str(const TFrameId&) const;

public:
  // enum { SYMBOL_TICK_1 = -100, SYMBOL_TICK_2 = -200 };
  static QString SYMBOL_TICK_1, SYMBOL_TICK_2, SYMBOL_NULL_CELL, SYMBOL_HYPHEN;
  // special instruction strings for id=1(*5)
  static QString CEL_MARK_1, CEL_MARK_2;

  XdtsFrameDataItem() : m_id(Default) {}
  XdtsFrameDataItem(QString fId) : m_id(Default) { m_values.append(fId); }
  void read(const QJsonObject& json);
  void write(QJsonObject& json) const;
  FrameData getFrameData() const;
};

//"description": "Individual layer frame information",
class XdtsTrackFrameItem {
  //"description": "Frame instruction information",
  QList<XdtsFrameDataItem> m_data;

  //"description": "Frame No.(*5)",
  // (*5) Set as 0 when specifying the first frame.
  //"minimum" : 0
  int m_frame;

  //"required": ["data", "frame"]
public:
  XdtsTrackFrameItem() = default;
  XdtsTrackFrameItem(int frame, QString fId) : m_frame(frame) {
    m_data.append(XdtsFrameDataItem(fId));
  }
  void read(const QJsonObject& json);
  void write(QJsonObject& json) const;
  QPair<int, FrameData> frameFdata() const;
};

//"description": "Individual field layer info",
class XdtsFieldTrackItem {
  //"description": "Individual layer frame information",
  QList<XdtsTrackFrameItem> m_frames;

  //"description":  "Layer No.(*6)",
  // (*6) Set as 0 for the bottom layer.
  // corresponds to column numbers in OT
  int m_trackNo;
  // "minimum" : 0

  //"required": ["frames", "trackNo"]
public:
  XdtsFieldTrackItem(int trackNo = 0) : m_trackNo(trackNo) {}
  void read(const QJsonObject& json);
  void write(QJsonObject& json) const;
  bool isEmpty() const { return m_frames.isEmpty(); }
  int getTrackNo() const { return m_trackNo; }
  QVector<FrameData> getCellFrameDataTrack(QList<int>& tick1, QList<int>& tick2,
                                           bool& isHoldFrame) const;

  void addFrame(int frame, QString fId) {
    m_frames.append(XdtsTrackFrameItem(frame, fId));
  }
};

class XdtsTimeTableFieldItem {
  // "description": "Field type(*1)",
  FieldId m_fieldId;

  //"description": "Individual field layer info",
  QList<XdtsFieldTrackItem> m_tracks;

  //"required": ["fieldId", "tracks"]
public:
  XdtsTimeTableFieldItem(FieldId fieldId = CELL) : m_fieldId(fieldId) {}
  void read(const QJsonObject& json);
  void write(QJsonObject& json) const;
  bool isCellField() { return m_fieldId == CELL; }
  QList<int> getOccupiedColumns() const;
  QVector<FrameData> getColumnTrack(int col, QList<int>& tick1,
                                    QList<int>& tick2, bool& isHoldFrame) const;
};

class XdtsTimeTableHeaderItem {
  //"description": "Field type(*1)",
  FieldId m_fieldId;

  //"description": "Layer name array(*7)",
  //(*7) Specify layer names with trackNo's that match numbers counted as 0,1,2,
  // etc.
  QStringList m_names;

  //"required": ["fieldId", "names"]
public:
  XdtsTimeTableHeaderItem(FieldId fieldId = CELL) : m_fieldId(fieldId) {}
  void read(const QJsonObject& json);
  void write(QJsonObject& json) const;
  bool isCellField() { return m_fieldId == CELL; }
  QStringList getLayerNames() const { return m_names; }

  void addName(QString name) { m_names.append(name); }
};

class XdtsTimeTableItem {
  //"description": "Individual field info",
  QList<XdtsTimeTableFieldItem> m_fields;
  int m_cellFieldIndex = -1;
  //"description":  "Timesheet total frames",
  //"minimum" : 1
  int m_duration;

  //"description": "Timesheet name",
  QString m_name;

  // "description": "Individual field layer name",
  QList<XdtsTimeTableHeaderItem> m_timeTableHeaders;
  int m_cellHeaderIndex = -1;
  //"required": ["duration", "name", "timeTableHeaders"]

public:
  void read(const QJsonObject& json);
  void write(QJsonObject& json) const;
  QStringList getLevelNames() const;
  XdtsTimeTableFieldItem getCellField() { return m_fields[m_cellFieldIndex]; }
  XdtsTimeTableHeaderItem getCellHeader() {
    return m_timeTableHeaders[m_cellHeaderIndex];
  }
  int getDuration() { return m_duration; }
  bool isEmpty() {
    return m_duration == 0 || m_fields.isEmpty() ||
           m_timeTableHeaders.isEmpty();
  }
};

// "$schema": "http://json-schema.org/draft-07/schema",
class XdtsData {
  XdtsHeader m_header;

  //"description": "Timesheet info",
  //"minItems" : 1,
  QList<XdtsTimeTableItem> m_timeTables;

  // "description": "XTDS file format version",
  enum Version { Ver_2018_11_29 = 5 } m_version;

  //"required": ["timeTables", "version"]
public:
  XdtsData(Version version = Ver_2018_11_29) : m_version(version) {}
  void read(const QJsonObject& json);
  void write(QJsonObject& json) const;
  QStringList getLevelNames() const;
  XdtsTimeTableItem& timeTable() { return m_timeTables[0]; }
  bool isEmpty() { return m_timeTables.isEmpty(); }
};

bool loadXdtsScene(XdtsData* data, const QString& scenePath);

#endif