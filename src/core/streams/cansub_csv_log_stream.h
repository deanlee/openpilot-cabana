#pragma once

#include <QStringList>
#include <vector>

#include "file_stream.h"

class CansubCsvLogStream : public FileStream {
  Q_OBJECT

 public:
  CansubCsvLogStream(QObject* parent, const QStringList& file_paths);

 protected:
  std::vector<ParsedCanFrame> parseFile(const QString& file_path) override;
};
