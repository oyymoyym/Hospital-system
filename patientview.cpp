#include "patientview.h"
#include "ui_patientview.h"
#include "idatabase.h"

#include <QMessageBox>

PatientView::PatientView(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::PatientView)
{
    ui->setupUi(this);

    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);       // 点击选中整行
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);     // 只能单选一行
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);        // 禁止直接在表格内双击编辑
    ui->tableView->setAlternatingRowColors(true);                            // 隔行变色

    IDatabase &iDatabase = IDatabase::getInstance();
    if (iDatabase.initPatientModel()) {
        ui->tableView->setModel(iDatabase.patientTabModel);
        ui->tableView->setSelectionModel(iDatabase.thePatientSelection);
    }


}

PatientView::~PatientView()
{
    delete ui;
}

void PatientView::on_btAdd_clicked()
{
    int currow=IDatabase::getInstance().addNewPatient();
    emit goPatientEditView(currow);
}


void PatientView::on_btSearch_clicked()
{
    QString filter=QString("name like '%%1%'").arg(ui->txtSearch->text());
    IDatabase::getInstance().searchPatient(filter);
}


void PatientView::on_btDelete_clicked()
{
    QSqlTableModel *model = IDatabase::getInstance().patientTabModel;
    QModelIndex curIndex = IDatabase::getInstance().thePatientSelection->currentIndex();
    if (!curIndex.isValid()) {
        QMessageBox::information(this, "提示", "请先在列表中选择要删除的患者");
        return;
    }

    // 用字段名取值，比写死列号稳（Patient 列序：ID, ID_CARD, NAME, ...）
    QString name = model->record(curIndex.row()).value("NAME").toString();

    if (QMessageBox::question(this, "确认删除",
                              QString("确定要删除患者「%1」吗？该操作不可撤销。").arg(name),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;

    if (IDatabase::getInstance().deleteCurrentPatient())
        QMessageBox::information(this, "完成", "删除成功");
    else
        QMessageBox::critical(this, "删除失败", "删除失败：" + model->lastError().text());
}


void PatientView::on_btEdit_clicked()
{
    QModelIndex curIndex =IDatabase::getInstance().thePatientSelection->currentIndex();

    emit goPatientEditView(curIndex.row());

}

