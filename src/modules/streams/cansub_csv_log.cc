#include "cansub_csv_log.h"

#include <QApplication>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "core/streams/cansub_csv_log_stream.h"
#include "modules/settings/settings.h"

CansubCsvLogWidget::CansubCsvLogWidget(QWidget* parent) : AbstractStreamWidget(parent) {
  QVBoxLayout* main_layout = new QVBoxLayout(this);
  main_layout->addStretch(1);

  QHBoxLayout* file_layout = new QHBoxLayout();
  file_edit_ = new QLineEdit(this);
  file_edit_->setReadOnly(true);
  file_edit_->setPlaceholderText(tr("Select CANsub CSV log file(s) (.csv)"));

  QPushButton* browse_btn = new QPushButton(tr("Browse..."), this);
  file_layout->addWidget(new QLabel(tr("CSV file(s)"), this));
  file_layout->addWidget(file_edit_, 1);
  file_layout->addWidget(browse_btn);
  main_layout->addLayout(file_layout);

  main_layout->addStretch(1);
  setFocusProxy(file_edit_);
  emit enableOpenButton(false);

  if (!settings.last_cansub_csv_files.isEmpty()) {
    file_paths_ = settings.last_cansub_csv_files;
    file_edit_->setText(file_paths_.size() == 1 ? file_paths_.first()
                                                : tr("%1 files selected").arg(file_paths_.size()));
    emit enableOpenButton(true);
  }

  connect(browse_btn, &QPushButton::clicked, this, [this]() {
    QStringList files = QFileDialog::getOpenFileNames(this, tr("Open CANsub CSV Log File(s)"),
                                                     settings.last_dir,
                                                     tr("CANsub CSV Files (*.csv);;All Files (*)"));
    if (!files.isEmpty()) {
      file_paths_ = files;
      settings.last_dir = QFileInfo(files.first()).absolutePath();
      file_edit_->setText(files.size() == 1 ? files.first()
                                            : tr("%1 files selected").arg(files.size()));
      emit enableOpenButton(true);
    }
  });
}

AbstractStream* CansubCsvLogWidget::open() {
  if (file_paths_.isEmpty()) {
    QMessageBox::warning(this, tr("No file selected"), tr("Please select a CANsub CSV log file."));
    return nullptr;
  }

  auto* stream = new CansubCsvLogStream(qApp, file_paths_);
  if (stream->maxSeconds() == 0) {
    QMessageBox::warning(this, tr("Failed to open"),
                         tr("Could not parse any CAN frames from the selected file(s).\n\n"
                            "Ensure the files are valid CANsub CSV logs (webCAN trace export or python-can-cansub)."));
    delete stream;
    return nullptr;
  }
  settings.last_cansub_csv_files = file_paths_;
  return stream;
}
