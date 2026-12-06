#include "cansub_csv_log_stream.h"

#include <QFile>
#include <QTextStream>
#include <algorithm>
#include <cstring>

// CANsub CSV format (webCAN trace export, python-can-cansub logger), BusChannel is 1-based:
//   TimestampEpoch;BusChannel;ID;IDE;DLC;DataLength;Dir;EDL;BRS;ESI;RTR;DataBytes
//   1764648893.000100;1;123;0;8;8;0;0;0;0;0;0102030405060708
//   1764648893.000200;2;18FEF100;1;15;64;0;1;1;0;0;000102...3F   (CAN FD, 64 bytes)
//   1764648893.000300;1;7DF;0;0;0;1;0;0;0;1;                     (remote frame, no data)

CansubCsvLogStream::CansubCsvLogStream(QObject* parent, const QStringList& file_paths)
    : FileStream(parent, file_paths) {
  loadParsedFiles();
}

std::vector<ParsedCanFrame> CansubCsvLogStream::parseFile(const QString& file_path) {
  QFile file(file_path);
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    qWarning() << "CansubCsvLogStream: failed to open" << file_path;
    return {};
  }

  QTextStream ts(&file);
  if (!ts.readLine().trimmed().startsWith("TimestampEpoch;BusChannel;ID;", Qt::CaseInsensitive)) {
    qWarning() << "CansubCsvLogStream: missing CANsub CSV header in" << file_path;
    return {};
  }

  std::vector<ParsedCanFrame> frames;
  int skipped = 0;
  while (!ts.atEnd()) {
    const QString line = ts.readLine().trimmed();
    if (line.isEmpty()) continue;

    const QStringList c = line.split(';');
    if (c.size() < 12) {
      ++skipped;
      continue;
    }

    bool ts_ok = false, bus_ok = false, id_ok = false, len_ok = false;
    const double secs = c[0].toDouble(&ts_ok);
    const int channel = c[1].toInt(&bus_ok);
    const uint32_t address = c[2].toUInt(&id_ok, 16);
    const int length = c[5].toInt(&len_ok);
    // Remote frames carry no data; otherwise DataLength must match the payload (up to 64 bytes for CAN FD)
    const bool remote = c[10].trimmed() == "1";
    const QByteArray data = remote ? QByteArray() : QByteArray::fromHex(c[11].trimmed().toLatin1());
    if (!ts_ok || !bus_ok || !id_ok || !len_ok || channel < 1 || data.size() > 64 ||
        (!remote && data.size() != length)) {
      ++skipped;
      continue;
    }

    ParsedCanFrame f{};
    f.rel_ns = static_cast<uint64_t>(secs * 1e9);  // absolute here, made file-relative below
    f.bus = static_cast<uint8_t>(channel - 1);
    f.address = address;
    f.size = static_cast<uint8_t>(data.size());
    memcpy(f.data, data.constData(), f.size);
    frames.push_back(f);
  }

  if (skipped > 0) {
    qWarning() << "CansubCsvLogStream: skipped" << skipped << "invalid rows in" << file_path;
  }
  if (!frames.empty()) {
    // Use the earliest timestamp as t0, so rows out of order can't underflow
    const uint64_t t0_ns = std::min_element(frames.begin(), frames.end(), [](const auto& a, const auto& b) {
                             return a.rel_ns < b.rel_ns;
                           })->rel_ns;
    for (auto& f : frames) f.rel_ns -= t0_ns;
  }
  return frames;
}
