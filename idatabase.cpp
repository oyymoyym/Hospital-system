#include "idatabase.h"
#include <QUuid>

void IDatabase::ininDatabase()
{
    database=QSqlDatabase::addDatabase("QSQLITE");
    QString aFile="D:/azuoye/qt/lab3/code/lab3.db";
    database.setDatabaseName(aFile);

    if(!database.open()){
        qDebug()<< "failed to open database";
    }else
        qDebug()<< "open database is ok";
}

bool IDatabase::initPatientModel()
{
    patientTabModel=new QSqlTableModel(this,database);
    patientTabModel->setTable("patient");
    patientTabModel->setEditStrategy(QSqlTableModel::OnManualSubmit); //数据保存方式
    patientTabModel->setSort(patientTabModel->fieldIndex("name"),Qt::AscendingOrder);
    if(!(patientTabModel)->select())
        return false;
    thePatientSelection=new QItemSelectionModel(patientTabModel);
    return true;
}

int IDatabase::addNewPatient()
{
    patientTabModel->insertRow(patientTabModel->rowCount(),QModelIndex());
    QModelIndex curIndex=patientTabModel->index(patientTabModel->rowCount()-1,1);

    int curRecNo = curIndex.row();
    QSqlRecord curRec = patientTabModel->record(curRecNo); //获取当前记录
    curRec.setValue("CREATEDTIMESTAMP", QDateTime::currentDateTime().toString("yyyy-MM-dd"));
    curRec.setValue("ID", QUuid::createUuid().toString(QUuid::WithoutBraces));

    patientTabModel->setRecord(curRecNo,curRec);
    return curIndex.row();
}

bool IDatabase::searchPatient(QString filter)
{
    patientTabModel->setFilter(filter);
    return patientTabModel->select();
}

bool IDatabase::deleteCurrentPatient()
{
    QModelIndex curIndex = thePatientSelection->currentIndex();
    patientTabModel->removeRow(curIndex.row());
    patientTabModel->submitAll();
    patientTabModel->select();

}

bool IDatabase::submitPatientEdit()
{
    return patientTabModel->submitAll();
}

void IDatabase::revertPatientEdit()
{
    patientTabModel->revert();
}

// ==================== 医生管理 ====================

bool IDatabase::initDoctorModel()
{
    if (!doctorTabModel) {
        doctorTabModel = new QSqlRelationalTableModel(this, database);
        doctorTabModel->setTable("Doctor");
        doctorTabModel->setEditStrategy(QSqlTableModel::OnManualSubmit); // 手动提交，点“保存”才写库

        // 外键：第 3 列 DEPARTMENT_ID -> Department.ID，显示 Department.NAME
        doctorTabModel->setRelation(DOCTOR_DEPT_COLUMN, QSqlRelation("Department", "ID", "NAME"));
        doctorTabModel->setSort(doctorTabModel->fieldIndex("NAME"), Qt::AscendingOrder);

        doctorTabModel->setHeaderData(0, Qt::Horizontal, "ID");
        doctorTabModel->setHeaderData(1, Qt::Horizontal, "工号");
        doctorTabModel->setHeaderData(2, Qt::Horizontal, "姓名");
        doctorTabModel->setHeaderData(DOCTOR_DEPT_COLUMN, Qt::Horizontal, "科室");
    } else {
        // 复用已建好的模型时清掉上次的查询条件，避免再次进入页面只看到过滤后的结果
        doctorTabModel->setFilter(QString());
    }

    if (!doctorTabModel->select()) {
        qDebug() << "doctor select failed:" << doctorTabModel->lastError().text();
        return false;
    }

    if (!theDoctorSelection)
        theDoctorSelection = new QItemSelectionModel(doctorTabModel);
    else
        theDoctorSelection->setModel(doctorTabModel);

    return true;
}

int IDatabase::addNewDoctor()
{
    if (!doctorTabModel)
        return -1;

    int row = doctorTabModel->rowCount();
    if (!doctorTabModel->insertRow(row)) {
        qDebug() << "insert doctor row failed:" << doctorTabModel->lastError().text();
        return -1;
    }

    // Doctor.ID 是 NOT NULL 主键，必须给值，否则 submitAll 会因约束失败
    QString newId = QUuid::createUuid().toString().remove('{').remove('}');
    doctorTabModel->setData(doctorTabModel->index(row, 0), newId);
    return row;
}

bool IDatabase::searchDoctor(QString filter)
{
    if (!doctorTabModel)
        return false;

    doctorTabModel->setFilter(filter);
    bool ok = doctorTabModel->select();
    if (!ok)
        qDebug() << "doctor search failed:" << doctorTabModel->lastError().text();
    return ok;
}

bool IDatabase::deleteCurrentDoctor()
{
    if (!doctorTabModel || !theDoctorSelection)
        return false;

    QModelIndex curIndex = theDoctorSelection->currentIndex();
    if (!curIndex.isValid())
        return false;

    doctorTabModel->removeRow(curIndex.row());
    if (!doctorTabModel->submitAll()) {
        qDebug() << "delete doctor failed:" << doctorTabModel->lastError().text();
        doctorTabModel->revertAll();   // 删除失败要回滚，避免模型停在待提交状态
        return false;
    }
    doctorTabModel->select();
    return true;
}

bool IDatabase::submitDoctorEdit()
{
    if (!doctorTabModel)
        return false;

    if (!doctorTabModel->submitAll()) {
        qDebug() << "submit doctor failed:" << doctorTabModel->lastError().text();
        return false;
    }
    doctorTabModel->select();          // 提交成功后重新查询，保证列表与库一致
    return true;
}

void IDatabase::revertDoctorEdit()
{
    if (!doctorTabModel)
        return;

    doctorTabModel->revertAll();       // 连“新增的待提交行”一起撤销
    doctorTabModel->select();
}

QList<QPair<QString, QString> > IDatabase::allDepartments()
{
    QList<QPair<QString, QString> > list;
    QSqlQuery query(database);
    if (query.exec("select ID, NAME from Department order by NAME")) {
        while (query.next())
            list.append(qMakePair(query.value(0).toString(), query.value(1).toString()));
    } else {
        qDebug() << "query department failed:" << query.lastError().text();
    }
    return list;
}

QString IDatabase::userLogin(QString userName, QString password)
{
    QSqlQuery query; //查询出当前记录的所有字段
    query.prepare("select username,password from user where username = :USER");
    query.bindValue(":USER", userName);
    query.exec();

    if (query.first() && query.value("username").isValid()) {
        QString passwd = query.value("password").toString();
        if (passwd == password) {
            qDebug()<<"login ok";
            return "loginOK";
        } else {
            qDebug()<<"wrong Password";
            return "wrongPassword";
        }
    } else {
        qDebug() << "no such user";
        return "wrongUsername";
}
}

IDatabase::IDatabase(QObject *parent) : QObject(parent)
{
    ininDatabase();
}
