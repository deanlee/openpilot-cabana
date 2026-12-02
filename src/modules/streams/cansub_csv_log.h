#pragma once

#include <QLineEdit>
#include <QStringList>

#include "abstract.h"

class CansubCsvLogWidget : public AbstractStreamWidget {
  Q_OBJECT

 public:
  CansubCsvLogWidget(QWidget* parent = nullptr);
  AbstractStream* open() override;

 private:
  QLineEdit* file_edit_;
  QStringList file_paths_;
};
