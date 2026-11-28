#include "departmenteditview.h"
#include "ui_departmenteditview.h"
#include "idatabase.h"

#include <QMessageBox>

DepartmentEditView::DepartmentEditView(QWidget *parent, int rowNo) :
    QWidget(parent),
    ui(new Ui::DepartmentEditView),
    dataMapper(nullptr),
    currentRow(rowNo)
{
    ui->setupUi(this);

    QSqlTableModel *model = IDatabase::getInstance().departmentTabModel;
    if (!model) {
        QMessageBox::critical(this, "错误", "科室数据模型未初始化");
        return;
    }

    // 用 QDataWidgetMapper 负责“回显”，保存时再显式写回模型
    dataMapper = new QDataWidgetMapper(this);
    dataMapper->setModel(model);
    dataMapper->setSubmitPolicy(QDataWidgetMapper::ManualSubmit);
    dataMapper->addMapping(ui->dbEditID, model->fieldIndex("ID"));
    dataMapper->addMapping(ui->dbEditName, model->fieldIndex("NAME"));
    dataMapper->setCurrentIndex(rowNo);     // 关键：不设置的话控件不会绑定任何一行
}

DepartmentEditView::~DepartmentEditView()
{
    delete ui;
}

void DepartmentEditView::on_btSave_clicked()
{
    QSqlTableModel *model = IDatabase::getInstance().departmentTabModel;
    if (!model)
        return;

    if (currentRow < 0 || currentRow >= model->rowCount()) {
        QMessageBox::warning(this, "提示", "要保存的记录已不存在，请返回列表重新操作");
        return;
    }

    QString name = ui->dbEditName->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, "提示", "科室名称不能为空");
        ui->dbEditName->setFocus();
        return;
    }

    // 重名校验：修改时要把自己排除掉，否则改别的字段会误报重复
    QString curId = model->data(model->index(currentRow, 0)).toString();
    if (IDatabase::getInstance().departmentNameExists(name, curId)) {
        QMessageBox::warning(this, "提示", QString("科室「%1」已存在，请换一个名称").arg(name));
        ui->dbEditName->setFocus();
        return;
    }

    // 把界面上的值显式写回模型（不依赖 AutoSubmit，数据流向更可控）
    if (!model->setData(model->index(currentRow, model->fieldIndex("NAME")), name)) {
        QMessageBox::warning(this, "提示", "科室名称写入失败");
        return;
    }

    if (IDatabase::getInstance().submitDepartmentEdit()) {
        emit goPreviousView();
    } else {
        QMessageBox::critical(this, "保存失败", "写入数据库失败：" + model->lastError().text());
    }
}

void DepartmentEditView::on_btCancel_clicked()
{
    IDatabase::getInstance().revertDepartmentEdit();   // 撤销全部未提交改动（含新增的空行）
    emit goPreviousView();
}
