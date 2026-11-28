#ifndef IDATABASE_H
#define IDATABASE_H

#include <QObject>
#include <QList>
#include <QPair>
#include <QString>
#include <QtSql>
#include <QSqlDatabase>
#include <QDataWidgetMapper>

// Doctor 表中 DEPARTMENT_ID 所在的列序号（0:ID 1:EMPLOYEENO 2:NAME 3:DEPARTMENT_ID）
#define DOCTOR_DEPT_COLUMN 3
class IDatabase : public QObject
{
    Q_OBJECT
public:

    static IDatabase &getInstance()
    {
        static IDatabase instance;
        return instance;
    }

    QString userLogin(QString useName,QString pasword);

private:
    explicit IDatabase(QObject *parent = nullptr);

    IDatabase(IDatabase const &)=delete;
    void operator=(IDatabase const &)=delete;

    QSqlDatabase database;

    void ininDatabase();

signals:


public:
    bool initPatientModel();
    int addNewPatient();
    QSqlTableModel *patientTabModel;
    QItemSelectionModel *thePatientSelection;
    bool searchPatient(QString filter);
    bool deleteCurrentPatient();
    bool submitPatientEdit();
    void revertPatientEdit();

    // ===== 医生管理 =====
    // Doctor.DEPARTMENT_ID 是指向 Department.ID 的外键，
    // 所以这里用 QSqlRelationalTableModel，列表里直接显示科室名称
    bool initDoctorModel();
    int addNewDoctor();
    QSqlRelationalTableModel *doctorTabModel = nullptr;
    QItemSelectionModel *theDoctorSelection = nullptr;
    bool searchDoctor(QString filter);
    bool deleteCurrentDoctor();
    bool submitDoctorEdit();
    void revertDoctorEdit();
    // 供编辑页填充“科室”下拉框：first = Department.ID，second = Department.NAME
    QList<QPair<QString, QString> > allDepartments();

};

#endif // IDATABASE_H
