#include "doctorview.h"
#include "ui_doctorview.h"
#include "idatabase.h"

#include <QHeaderView>
#include <QMessageBox>

DoctorView::DoctorView(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::DoctorView)
{
    ui->setupUi(this);

    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);       // 点击选中整行
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);      // 只能单选一行
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);        // 表格内不允许直接编辑
    ui->tableView->setAlternatingRowColors(true);                             // 隔行变色
    ui->tableView->verticalHeader()->setVisible(false);                       // 隐藏行号列
    ui->tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); // 列宽自适应，避免表头被裁

    IDatabase &iDatabase = IDatabase::getInstance();
    if (iDatabase.initDoctorModel()) {
        ui->tableView->setModel(iDatabase.doctorTabModel);
        ui->tableView->setSelectionModel(iDatabase.theDoctorSelection);
    } else {
        QMessageBox::critical(this, "错误", "医生数据加载失败：" +
                              IDatabase::getInstance().doctorTabModel->lastError().text());
    }
}

DoctorView::~DoctorView()
{
    delete ui;
}

void DoctorView::on_btAdd_clicked()
{
    int curRow = IDatabase::getInstance().addNewDoctor();
    if (curRow < 0) {
        QMessageBox::warning(this, "提示", "新增记录失败，请检查数据库连接");
        return;
    }
    emit goDoctorEditView(curRow);
}

void DoctorView::on_btSearch_clicked()
{
    QString key = ui->txtSearch->text().trimmed();
    QString filter;
    if (!key.isEmpty()) {
        QString safe = key;
        safe.replace("'", "''");     // 单引号转义，避免拼 SQL 出错

        filter = QString("Doctor.NAME like '%%1%' or Doctor.EMPLOYEENO like '%%1%'").arg(safe);
    }
    if (!IDatabase::getInstance().searchDoctor(filter))
        QMessageBox::warning(this, "提示", "查询失败：" +
                             IDatabase::getInstance().doctorTabModel->lastError().text());
}

void DoctorView::on_btDelete_clicked()
{
    QModelIndex curIndex = IDatabase::getInstance().theDoctorSelection->currentIndex();
    if (!curIndex.isValid()) {
        QMessageBox::information(this, "提示", "请先在列表中选择要删除的医生");
        return;
    }

    QString name = IDatabase::getInstance().doctorTabModel->data(
                IDatabase::getInstance().doctorTabModel->index(curIndex.row(), 2)).toString();
    if (QMessageBox::question(this, "确认删除",
                              QString("确定要删除医生「%1」吗？该操作不可撤销。").arg(name),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;

    if (IDatabase::getInstance().deleteCurrentDoctor())
        QMessageBox::information(this, "完成", "删除成功");
    else
        QMessageBox::critical(this, "删除失败", "删除失败：" +
                              IDatabase::getInstance().doctorTabModel->lastError().text());
}

void DoctorView::on_btEdit_clicked()
{
    QModelIndex curIndex = IDatabase::getInstance().theDoctorSelection->currentIndex();
    if (!curIndex.isValid()) {
        QMessageBox::information(this, "提示", "请先在列表中选择要修改的医生");
        return;
    }
    emit goDoctorEditView(curIndex.row());
}
