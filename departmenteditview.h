#ifndef DEPARTMENTEDITVIEW_H
#define DEPARTMENTEDITVIEW_H

#include <QWidget>
#include <QDataWidgetMapper>

namespace Ui {
class DepartmentEditView;
}

class DepartmentEditView : public QWidget
{
    Q_OBJECT

public:
    explicit DepartmentEditView(QWidget *parent = nullptr, int rowNo = 0);
    ~DepartmentEditView();

private slots:
    void on_btSave_clicked();

    void on_btCancel_clicked();

private:
    Ui::DepartmentEditView *ui;
    QDataWidgetMapper *dataMapper;
    int currentRow;                       // 当前编辑的是模型里的第几行

signals:
    void goPreviousView();
};

#endif // DEPARTMENTEDITVIEW_H
