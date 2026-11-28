#include "doctoreditview.h"
#include "ui_doctoreditview.h"
#include "idatabase.h"

#include <QMessageBox>

DoctorEditView::DoctorEditView(QWidget *parent, int rowNo) :
    QWidget(parent),
    ui(new Ui::DoctorEditView),
    dataMapper(nullptr),
    currentRow(rowNo)
{
    ui->setupUi(this);

    QSqlRelationalTableModel *model = IDatabase::getInstance().doctorTabModel;
    if (!model) {
        QMessageBox::critical(this, "错误", "医生数据模型未初始化");
        return;
    }

    // 科室下拉框：从 Department 表读取，显示科室名称，附带保存科室 ID
    QList<QPair<QString, QString> > depts = IDatabase::getInstance().allDepartments();
    for (int i = 0; i < depts.size(); ++i)
        ui->dbComboDepartment->addItem(depts.at(i).second, depts.at(i).first);

    // 普通字段用 QDataWidgetMapper 负责“回显”，保存时再显式写回模型
    dataMapper = new QDataWidgetMapper(this);
    dataMapper->setModel(model);
    dataMapper->setSubmitPolicy(QDataWidgetMapper::ManualSubmit);
    dataMapper->addMapping(ui->dbEditID, model->fieldIndex("ID"));
    dataMapper->addMapping(ui->dbEditEmployeeNo, model->fieldIndex("EMPLOYEENO"));
    dataMapper->addMapping(ui->dbEditName, model->fieldIndex("NAME"));
    dataMapper->setCurrentIndex(rowNo);     // 关键：不设置的话控件不会绑定任何一行

    // 科室列是外键，QSqlRelationalTableModel 在该列给出的是科室名称，按名称定位下拉项
    QString deptName = model->data(model->index(rowNo, DOCTOR_DEPT_COLUMN)).toString();
    int comboIndex = ui->dbComboDepartment->findText(deptName);
    ui->dbComboDepartment->setCurrentIndex(comboIndex);   // 找不到时为 -1，提示用户选择
}

DoctorEditView::~DoctorEditView()
{
    delete ui;
}

void DoctorEditView::on_btSave_clicked()
{
    QSqlRelationalTableModel *model = IDatabase::getInstance().doctorTabModel;
    if (!model)
        return;

    if (currentRow < 0 || currentRow >= model->rowCount()) {
        QMessageBox::warning(this, "提示", "要保存的记录已不存在，请返回列表重新操作");
        return;
    }

    // 必要字段检查
    if (ui->dbEditEmployeeNo->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "提示", "工号不能为空");
        ui->dbEditEmployeeNo->setFocus();
        return;
    }
    if (ui->dbEditName->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "提示", "姓名不能为空");
        ui->dbEditName->setFocus();
        return;
    }
    if (ui->dbComboDepartment->count() == 0) {
        QMessageBox::warning(this, "提示", "Department 表中还没有科室数据，请先添加科室");
        return;
    }
    if (ui->dbComboDepartment->currentIndex() < 0) {
        QMessageBox::warning(this, "提示", "请选择科室");
        return;
    }

    // 把界面上的值显式写回模型（不依赖 AutoSubmit，数据流向更可控）
    model->setData(model->index(currentRow, model->fieldIndex("EMPLOYEENO")),
                   ui->dbEditEmployeeNo->text().trimmed());
    model->setData(model->index(currentRow, model->fieldIndex("NAME")),
                   ui->dbEditName->text().trimmed());

    // 外键列必须写入外键值（Department.ID），由 QSqlRelationalTableModel 落库；
    // 注意：这一列读取时返回的是科室名称，但写入时传名称会失败，只能传 ID
    QString deptId = ui->dbComboDepartment->currentData().toString();
    if (!model->setData(model->index(currentRow, DOCTOR_DEPT_COLUMN), deptId)) {
        QMessageBox::warning(this, "提示", "科室写入失败，请重新选择科室");
        return;
    }

    if (IDatabase::getInstance().submitDoctorEdit()) {
        emit goPreviousView();
    } else {
        QMessageBox::critical(this, "保存失败", "写入数据库失败：" + model->lastError().text());
    }
}

void DoctorEditView::on_btCancel_clicked()
{
    IDatabase::getInstance().revertDoctorEdit();   // 撤销全部未提交改动（含新增的空行）
    emit goPreviousView();
}
