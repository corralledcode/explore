//
// Created by peterglenn on 12/21/25.
//

#ifndef EXPLORE_FCINSTANCE_H
#define EXPLORE_FCINSTANCE_H
#include <string>
#include <vector>
#include "config.h"
#include "querytab.h"
#include "SyntaxHighlighter.h"
#include "ui_mainwindow.h"

struct randomizer {
    std::string name;
    LONGINT dim;
    bool p;
    float edgecnt;
    LONGINT cnt;
};

QStringList parsesemicolondelimeted(QString input, char delimiter);
void removestring( std::vector<std::string>& parameters, const std::string& str );
void addstring( QStringList& parameters, const QString& str );
QString tosemicolondelimeted( const QStringList& parameters );

class fcinstance {
public:
    QStringList storedprocedurefilenames {};
    QStringList pythonfilenames {};
    QString outfilename;
    bool outoverwrite;
    bool outpassed; // if wished, set default check state in Qt
    QString outputfilename;
    QStringList graphfilenames {};
    QStringList inlinegraphs {};

    int threadcount = 0;
    bool setthreadcount = false;

    bool fingerprint = false;
    bool prefingerprint = false;
    bool postfingerprint = false;
    bool automorphisms = false;
    bool fpsorted = true;
    bool fppassed = true;

    QStringList verbositylevels {};
    QStringList verbosityfilenames {};


    bool randomizersbool = false;
    std::vector<randomizer> randomizers {};

    QStringList queries {};
    measuretype mt;

    QStringList parse();
    void reverseparse(const std::string&);
};

class fcinstanceQtbridge {
    public:
    int tabtoduplicate = 0;
    fcinstance fc;
    Ui::MainWindow *ui;
    QTabWidget* tab;

    int visibleindex = 0;

    std::vector<MyHighlighter*> highlighters {};

    fcinstanceQtbridge( Ui::MainWindow* uiin, QueryTabWidget* tab );
    ~fcinstanceQtbridge();

    void passparameterstowidgets();

    void addstoredprocedurefiles( const QString& filename );
    void removestoredprocedurefiles( const QString& filename );
    void addpythonfiles( const QString& filename );
    void removepythonfiles( const QString& filename );
    void addgraphfiles( const QString& filename );
    void removegraphfiles( const QString& filename );
    void addinlinegraphs( const QString& filename );
    void removeinlinegraphs( const QString& filename );
    void setquery( const QString& query );
    void setcr1( const QString& cr1 );
    void setcr2( const QString& cr2 );
    void setcr3( const QString& cr3 );
    void setrandomizer( const randomizer& r );
    void clearrandomizer();
    void addverbosity( const QString& name );
    void removeverbosity( const QString& name );
    void addverbosityfile( const QString& filename );
    void removeverbosityfile( const QString& filename );
    void setquerytype( const QString& mt );
    void populatefcparameters();
    void setoutfile( const QString& filename );
    int runQuerypostpopulate(Ui::MainWindow* ui, QObject* t);
    int logQuerypostpopulate();
    int runQuery(Ui::MainWindow* ui, QObject* t);
    int logQuery();
    int runandlogQuery(Ui::MainWindow* ui, QObject* t);


};



#endif //EXPLORE_FCINSTANCE_H