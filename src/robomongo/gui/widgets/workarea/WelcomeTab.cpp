#include "robomongo/gui/widgets/workarea/WelcomeTab.h"

#if defined(HAVE_WEBENGINE) && !defined(__linux__)  // --------------------- Windows, macOS impl --------------------------// 

#include <QtWebEngineWidgets>
#include <QDesktopServices>

namespace Robomongo {

    // ------------------ WelcomeTab
    WelcomeTab::WelcomeTab(QScrollArea *parent) :
        QWidget(parent), _parent(parent)
    {
        auto webView = new QWebEngineView(this);
        QUrl const URL {
            "http://files.studio3t.com/rm-feed_3t_io/1.4.3/index.html"        
        };
        webView->setPage(new MyWebPage(this));
        webView->page()->setUrl(URL);
        webView->setContextMenuPolicy(Qt::NoContextMenu);
        webView->page()->triggerAction(QWebEnginePage::WebAction::ReloadAndBypassCache);
        webView->page()->profile()->setHttpCacheType(QWebEngineProfile::HttpCacheType::NoCache);

        auto mainLayout = new QHBoxLayout;
        mainLayout->setContentsMargins(-10, -10, -1, -1);
        mainLayout->setSizeConstraint(QLayout::SetMinimumSize);
        mainLayout->addWidget(webView);
        setLayout(mainLayout);
    }

    // ------------------ MyWebPage
    bool MyWebPage::acceptNavigationRequest(
        QUrl const& url, NavigationType type, bool /*isMainFrame*/)
    {
        if (NavigationTypeLinkClicked == type) {
            QDesktopServices::openUrl(url);
            return false;
        }
        return true;
    }

#else   // -------------------------------- Linux impl. ------------------------------------// 

#include <QObject>
#include <QPushButton>
#include <QApplication>
#include <QLabel>
#include <QVBoxLayout>
#include <QPixmap>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDesktopServices>
#include <QScrollArea>
#include <QScrollBar>
#include <QEvent>
#include <QXmlStreamReader>
#include <QMessageBox>
#include <QToolButton>
#include <QMenu>

#include "robomongo/core/AppRegistry.h"
#include "robomongo/gui/GuiRegistry.h"
#include "robomongo/gui/MainWindow.h"
#include "robomongo/core/domain/App.h"
#include "robomongo/core/EventBus.h"
#include "robomongo/core/settings/SettingsManager.h"
#include "robomongo/core/settings/ConnectionSettings.h"
#include "robomongo/core/utils/Logger.h"       
#include "robomongo/core/utils/QtUtils.h"
#include "robomongo/utils/common.h"

namespace Robomongo
{
    bool deleteOldCacheFile(QString const& absFilePath);

    // ------------------ WelcomeTab
    WelcomeTab::WelcomeTab(QScrollArea *parent) :
        QWidget(parent), _parent(parent)
    {
        _pic1 = new QLabel(this);
        _blogsSection = new QLabel(this);
        _blogsHeader = new QLabel(this);
        _whatsNewHeader = new QLabel(this);
        _whatsNewText = new QLabel(this);
        _allBlogsButton = new QPushButton(this);
        _clearButton = new QPushButton(this);
        _blogLinksLay = new QVBoxLayout;
        
        // Initialize UI
        setWhatsNewHeaderAndText(tr("Welcome to Robo 3T"));
        
        auto mainLayout = new QVBoxLayout(this);
        mainLayout->addWidget(_whatsNewHeader);
        mainLayout->addWidget(_whatsNewText);
        mainLayout->addWidget(_blogsHeader);
        mainLayout->addLayout(_blogLinksLay);
        mainLayout->addWidget(_allBlogsButton);
        mainLayout->addWidget(_clearButton);
        setLayout(mainLayout);
    }

    WelcomeTab::~WelcomeTab() {}

    void WelcomeTab::resize() {
        // Not implemented for Linux
    }

    bool WelcomeTab::eventFilter(QObject *target, QEvent *event) {
        return QWidget::eventFilter(target, event);
    }

    void WelcomeTab::on_downloadTextReply(QNetworkReply* reply) {}
    void WelcomeTab::on_downloadPictureReply(QNetworkReply* reply) {}
    void WelcomeTab::on_downloadRssReply(QNetworkReply* reply) {}
    void WelcomeTab::on_allBlogsButton_clicked() {}

    void WelcomeTab::setWhatsNewHeaderAndText(QString const& str) {
        _whatsNewHeader->setText(str);
        _whatsNewText->setText("Welcome to Robo 3T - Modern MongoDB GUI");
    }

    bool deleteOldCacheFile(QString const& absFilePath) {
        QFile file(absFilePath);
        if (file.exists()) file.remove();
        return true;
    }

} // namespace Robomongo

#endif // -------------------------------- end of Linux ------------------------------------// 