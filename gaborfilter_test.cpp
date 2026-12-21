// Tests all classes and dialogs, used to measure the code coverage
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <QApplication>
#include <QDial>
#include <QPushButton>
#include <QSlider>
#include <QTimer>

#include "gaborfilter.h"
#include "gaborfiltermenudialog.h"
#include "gaborfilterwidget.h"
#include "qtgaborfiltermaindialog.h"
#include "qtgaborfiltermenudialog.h"
#include "qtgaborfilterwidget.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

void test_gabor_filter_widget()
{
  ribi::GaborFilterWidget w(1, 2, 30, 40, 0.5, 2.0, 3.0);
  check(w.GetWidth() == 30, "The widget has the width");
  ribi::GaborFilter * const f = w.GetGaborFilter();
  const ribi::GaborFilterWidget& const_w = w;
  check(const_w.GetGaborFilter() == f, "Read-only access to the filter");
  check(f->GetAngle() == 0.5, "GetAngle");
  check(f->GetFrequency() == 2.0, "GetFrequency");
  check(f->GetSigma() == 3.0, "GetSigma");
  check(f->GetMax() == 1.0, "GetMax");
  check(std::abs(f->GaborFunction(0.0, 0.0) - 1.0) < 0.0001, "The filter is one at the center");
  int n_changes = 0;
  f->m_signal_changed.connect([&n_changes]() { ++n_changes; });
  f->SetAngle(0.5);
  f->SetFrequency(2.0);
  f->SetSigma(3.0);
  check(n_changes == 0, "Setting the same values changes nothing");
  f->SetAngle(1.0);
  f->SetFrequency(4.0);
  f->SetSigma(5.0);
  check(n_changes == 3, "Setting other values is a change");
  try
  {
    f->SetSigma(0.0);
    check(false, "A sigma of zero is invalid");
  }
  catch (const std::logic_error&) {}
  check(f->SuggestSigma(2.0, 2.0) > 0.0, "SuggestSigma");
  std::stringstream s;
  s << w;
  check(s.str().find("<sigma>") != std::string::npos, "operator<<");
  check(!ribi::GaborFilter::GetVersion().empty(), "GaborFilter::GetVersion");
  check(!ribi::GaborFilter::GetVersionHistory().empty(), "GaborFilter::GetVersionHistory");
  check(!ribi::GaborFilterWidget::GetVersion().empty(), "GaborFilterWidget::GetVersion");
  check(!ribi::GaborFilterWidget::GetVersionHistory().empty(), "GaborFilterWidget::GetVersionHistory");
  check(!ribi::QtGaborFilterWidget::GetVersion().empty(), "QtGaborFilterWidget::GetVersion");
  check(!ribi::QtGaborFilterWidget::GetVersionHistory().empty(), "QtGaborFilterWidget::GetVersionHistory");
  try
  {
    ribi::GaborFilterWidget invalid(0, 0, 10, 10, 0.0, 1.0, 0.0);
    check(false, "A filter with a sigma of zero is invalid");
  }
  catch (const std::logic_error&) {}
}

void test_menu_dialog()
{
  ribi::ToolGaborFilterMenuDialog d;
  for (const std::string arg: {"--about", "--help", "--history", "--licence", "--version"})
  {
    check(d.Execute( {"GaborFilter", arg} ) == 0, "Command-line argument " + arg);
  }
  check(d.Execute( {"GaborFilter"} ) == 1, "Without arguments, show the help");
  check(d.Execute( {"GaborFilter", "-x"} ) == 0, "Show a Gabor filter");
}

/// Close every modal dialog regularly, so that a modal dialog does not block the test
void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer(qApp);
  QObject::connect(timer, &QTimer::timeout, []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(200);
}

void test_qt_main_dialog()
{
  ribi::QtToolGaborFilterMainDialog d;
  d.show();
  d.resize(300, 300);
  QApplication::processEvents();
  QDial * const dial = d.findChild<QDial*>("dial_angle");
  dial->setValue(dial->maximum() / 4);
  emit dial->sliderMoved(dial->value());
  for (const std::string name: {"slider_frequency", "slider_sigma"})
  {
    QSlider * const slider = d.findChild<QSlider*>(name.c_str());
    slider->setValue(slider->maximum() / 3);
    emit slider->sliderMoved(slider->value());
  }
  d.repaint();
  check(d.isVisible(), "The dialog is shown");
}

void test_qt_menu_dialog()
{
  ribi::QtToolGaborFilterMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start")->click();
  check(d.isVisible(), "The menu is visible");
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_gabor_filter_widget();
  test_menu_dialog();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_qt_main_dialog();
  test_qt_menu_dialog();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
