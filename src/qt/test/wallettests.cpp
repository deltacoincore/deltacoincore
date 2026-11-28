#include <qt/test/wallettests.h>
#include <qt/test/util.h>

#include <consensus/consensus.h>
#include <init.h>
#include <interfaces/chain.h>
#include <interfaces/node.h>
#include <base58.h>
#include <qt/bitcoinamountfield.h>
#include <qt/optionsmodel.h>
#include <qt/platformstyle.h>
#include <qt/qvalidatedlineedit.h>
#include <qt/sendcoinsdialog.h>
#include <qt/sendcoinsentry.h>
#include <qt/transactiontablemodel.h>
#include <qt/transactionrecord.h>
#include <qt/transactionview.h>
#include <qt/walletmodel.h>
#include <key_io.h>
#include <test/test_bitcoin.h>
#include <validation.h>
#include <wallet/wallet.h>
#include <qt/overviewpage.h>
#include <qt/receivecoinsdialog.h>
#include <qt/recentrequeststablemodel.h>
#include <qt/receiverequestdialog.h>

#include <memory>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QPushButton>
#include <QToolButton>
#include <QSettings>
#include <QTimer>
#include <QVBoxLayout>
#include <QTextEdit>
#include <QListView>
#include <QDialogButtonBox>

namespace
{
void TestStakeTransactionRecord()
{
    CMutableTransaction stake;
    stake.vin.emplace_back(COutPoint(uint256S("01"), 0));
    CTxOut marker;
    marker.SetEmpty();
    stake.vout.push_back(marker);
    stake.vout.emplace_back(100333 * COIN, CScript() << OP_TRUE);

    interfaces::WalletTx wtx{};
    wtx.tx = MakeTransactionRef(std::move(stake));
    wtx.txin_is_mine = {ISMINE_SPENDABLE};
    wtx.txout_is_mine = {ISMINE_NO, ISMINE_SPENDABLE};
    wtx.credit = 100333 * COIN;
    wtx.debit = 100000 * COIN;
    wtx.is_coinbase = false;
    wtx.is_coinstake = true;

    const QList<TransactionRecord> records = TransactionRecord::decomposeTransaction(wtx);
    QCOMPARE(records.size(), 1);
    QCOMPARE(records.front().type, TransactionRecord::Staked);
    QCOMPARE(records.front().credit, 333 * COIN);
    QCOMPARE(records.front().debit, CAmount{0});
    QVERIFY(!records.front().involvesWatchAddress);
    QVERIFY(records.front().address.empty());
    QVERIFY(records.front().stakeAddressIncomplete);

    // Synthetic destinations, including split payouts and multiple addresses.
    const CKeyID first(uint160(std::vector<unsigned char>(20, 1)));
    const CKeyID second(uint160(std::vector<unsigned char>(20, 2)));
    CMutableTransaction addressed(*wtx.tx);
    addressed.vout[1].scriptPubKey = GetScriptForDestination(first);
    wtx.tx = MakeTransactionRef(addressed);
    auto addressedRows = TransactionRecord::decomposeTransaction(wtx);
    QCOMPARE(addressedRows.front().address, EncodeDestination(first));
    QCOMPARE(addressedRows.front().stakeAddresses.size(), 1);
    QCOMPARE(addressedRows.front().credit, CAmount{333 * COIN});
    addressed.vout[1].nValue -= COIN;
    addressed.vout.emplace_back(COIN, GetScriptForDestination(first));
    wtx.txout_is_mine.push_back(ISMINE_SPENDABLE);
    wtx.tx = MakeTransactionRef(addressed);
    addressedRows = TransactionRecord::decomposeTransaction(wtx);
    QCOMPARE(addressedRows.front().stakeAddresses.size(), 1);
    QCOMPARE(addressedRows.front().address, EncodeDestination(first));
    QCOMPARE(addressedRows.front().credit, CAmount{333 * COIN});
    addressed.vout[2].scriptPubKey = GetScriptForDestination(second);
    wtx.tx = MakeTransactionRef(addressed);
    addressedRows = TransactionRecord::decomposeTransaction(wtx);
    QCOMPARE(addressedRows.front().stakeAddresses.size(), 2);
    QVERIFY(addressedRows.front().address.empty());
    QCOMPARE(addressedRows.front().credit, CAmount{333 * COIN});


    // Immature coinstakes expose zero through WalletTx::credit. The GUI must
    // still derive the reward from owned outputs and never show the principal
    // as a large negative amount while the row waits for maturity.
    wtx.credit = 0;
    const QList<TransactionRecord> immatureRecords = TransactionRecord::decomposeTransaction(wtx);
    QCOMPARE(immatureRecords.size(), 1);
    QCOMPARE(immatureRecords.front().type, TransactionRecord::Staked);
    QCOMPARE(immatureRecords.front().credit, 333 * COIN);
    QCOMPARE(immatureRecords.front().debit, CAmount{0});

    interfaces::WalletTxStatus status{};
    status.block_height = 100;
    status.depth_in_main_chain = 1;
    status.blocks_to_maturity = COINBASE_MATURITY;
    status.is_final = true;
    status.is_trusted = true;
    status.is_coinstake = true;
    status.is_in_main_chain = true;

    TransactionRecord record = records.front();
    record.updateStatus(status, 100, 0);
    QCOMPARE(record.status.status, TransactionStatus::Immature);
    QCOMPARE(record.status.matures_in, COINBASE_MATURITY);

    status.depth_in_main_chain = COINBASE_MATURITY + 1;
    status.blocks_to_maturity = 0;
    record.updateStatus(status, 120, 0);
    QCOMPARE(record.status.status, TransactionStatus::Confirmed);

    wtx.txin_is_mine = {ISMINE_WATCH_ONLY};
    const QList<TransactionRecord> watchedRecords = TransactionRecord::decomposeTransaction(wtx);
    QCOMPARE(watchedRecords.size(), 1);
    QVERIFY(watchedRecords.front().involvesWatchAddress);
}

void TestStakeOutputSplitting()
{
    const std::vector<CAmount> belowThreshold = GetCoinStakeOutputValues(19999 * COIN, 20000 * COIN);
    QCOMPARE(belowThreshold.size(), size_t{1});
    QCOMPARE(belowThreshold[0], 19999 * COIN);

    const std::vector<CAmount> atThreshold = GetCoinStakeOutputValues(20000 * COIN, 20000 * COIN);
    QCOMPARE(atThreshold.size(), size_t{2});
    QCOMPARE(atThreshold[0], 10000 * COIN);
    QCOMPARE(atThreshold[1], 10000 * COIN);

    const std::vector<CAmount> odd = GetCoinStakeOutputValues(20000 * COIN + 1, 20000 * COIN);
    QCOMPARE(odd.size(), size_t{2});
    QCOMPARE(odd[0] + odd[1], 20000 * COIN + 1);

    const std::vector<CAmount> disabled = GetCoinStakeOutputValues(50000 * COIN, 0);
    QCOMPARE(disabled.size(), size_t{1});
    QCOMPARE(disabled[0], 50000 * COIN);
}

//! Press "Yes" or "Cancel" buttons in modal send confirmation dialog.
void ConfirmSend(QString* text = nullptr, bool cancel = false)
{
    QTimer::singleShot(0, [text, cancel]() {
        for (QWidget* widget : QApplication::topLevelWidgets()) {
            if (widget->inherits("SendConfirmationDialog")) {
                SendConfirmationDialog* dialog = qobject_cast<SendConfirmationDialog*>(widget);
                if (text) *text = dialog->text();
                QAbstractButton* button = dialog->button(cancel ? QMessageBox::Cancel : QMessageBox::Yes);
                button->setEnabled(true);
                button->click();
            }
        }
    });
}

//! Send coins to address and return txid.
uint256 SendCoins(CWallet& wallet, SendCoinsDialog& sendCoinsDialog, const CTxDestination& address, CAmount amount, bool rbf)
{
    QVBoxLayout* entries = sendCoinsDialog.findChild<QVBoxLayout*>("entries");
    SendCoinsEntry* entry = qobject_cast<SendCoinsEntry*>(entries->itemAt(0)->widget());
    entry->findChild<QValidatedLineEdit*>("payTo")->setText(QString::fromStdString(EncodeDestination(address)));
    entry->findChild<BitcoinAmountField*>("payAmount")->setValue(amount);
    /* Litecon: Disabled RBF UI
    sendCoinsDialog.findChild<QFrame*>("frameFee")
        ->findChild<QFrame*>("frameFeeSelection")
        ->findChild<QCheckBox*>("optInRBF")
        ->setCheckState(rbf ? Qt::Checked : Qt::Unchecked);
    */
    uint256 txid;
    boost::signals2::scoped_connection c(wallet.NotifyTransactionChanged.connect([&txid](CWallet*, const uint256& hash, ChangeType status) {
        if (status == CT_NEW) txid = hash;
    }));
    ConfirmSend();
    bool invoked = QMetaObject::invokeMethod(&sendCoinsDialog, "on_sendButton_clicked");
    assert(invoked);
    return txid;
}

//! Find index of txid in transaction list.
QModelIndex FindTx(const QAbstractItemModel& model, const uint256& txid)
{
    QString hash = QString::fromStdString(txid.ToString());
    int rows = model.rowCount({});
    for (int row = 0; row < rows; ++row) {
        QModelIndex index = model.index(row, 0, {});
        if (model.data(index, TransactionTableModel::TxHashRole) == hash) {
            return index;
        }
    }
    return {};
}

//! Invoke bumpfee on txid and check results.
/* Deltacoin: Disable RBF
void BumpFee(TransactionView& view, const uint256& txid, bool expectDisabled, std::string expectError, bool cancel)
{
    QTableView* table = view.findChild<QTableView*>("transactionView");
    QModelIndex index = FindTx(*table->selectionModel()->model(), txid);
    QVERIFY2(index.isValid(), "Could not find BumpFee txid");

    // Select row in table, invoke context menu, and make sure bumpfee action is
    // enabled or disabled as expected.
    QAction* action = view.findChild<QAction*>("bumpFeeAction");
    table->selectionModel()->select(index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    action->setEnabled(expectDisabled);
    table->customContextMenuRequested({});
    QCOMPARE(action->isEnabled(), !expectDisabled);

    action->setEnabled(true);
    QString text;
    if (expectError.empty()) {
        ConfirmSend(&text, cancel);
    } else {
        ConfirmMessage(&text);
    }
    action->trigger();
    QVERIFY(text.indexOf(QString::fromStdString(expectError)) != -1);
}
*/

//! Simple qt wallet tests.
//
// Test widgets can be debugged interactively calling show() on them and
// manually running the event loop, e.g.:
//
//     sendCoinsDialog.show();
//     QEventLoop().exec();
//
// This also requires overriding the default minimal Qt platform:
//
//     src/qt/test/test_bitcoin-qt -platform xcb      # Linux
//     src/qt/test/test_bitcoin-qt -platform windows  # Windows
//     src/qt/test/test_bitcoin-qt -platform cocoa    # macOS
void TestGUI()
{
    // The fixture mines COINBASE_MATURITY blocks; add five mature rewards.
    TestChain100Setup test;
    for (int i = 0; i < 5; ++i) {
        test.CreateAndProcessBlock({}, GetScriptForRawPubKey(test.coinbaseKey.GetPubKey()));
    }
    auto chain = interfaces::MakeChain();
    std::shared_ptr<CWallet> wallet = std::make_shared<CWallet>(*chain, WalletLocation(), WalletDatabase::CreateMock());
    bool firstRun;
    wallet->LoadWallet(firstRun);
    {
        LOCK(wallet->cs_wallet);
        wallet->SetAddressBook(GetDestinationForKey(test.coinbaseKey.GetPubKey(), wallet->m_default_address_type), "", "receive");
        wallet->AddKeyPubKey(test.coinbaseKey, test.coinbaseKey.GetPubKey());
    }
    {
        auto locked_chain = wallet->chain().lock();
        WalletRescanReserver reserver(wallet.get());
        reserver.reserve();
        CWallet::ScanResult result = wallet->ScanForWalletTransactions(locked_chain->getBlockHash(0), {} /* stop_block */, reserver, true /* fUpdate */);
        QCOMPARE(result.status, CWallet::ScanResult::SUCCESS);
        QCOMPARE(result.last_scanned_block, chainActive.Tip()->GetBlockHash());
        QVERIFY(result.last_failed_block.IsNull());
    }
    wallet->SetBroadcastTransactions(true);

    // Create widgets for sending coins and listing transactions.
    std::unique_ptr<const PlatformStyle> platformStyle(PlatformStyle::instantiate("other"));
    SendCoinsDialog sendCoinsDialog(platformStyle.get());
    TransactionView transactionView(platformStyle.get());
    auto node = interfaces::MakeNode();
    OptionsModel optionsModel(*node);
    AddWallet(wallet);
    WalletModel walletModel(std::move(node->getWallets().back()), *node, platformStyle.get(), &optionsModel);
    RemoveWallet(wallet);
    sendCoinsDialog.setModel(&walletModel);
    transactionView.setModel(&walletModel);

    // Send two transactions, and verify they are added to transaction list.
    TransactionTableModel* transactionTableModel = walletModel.getTransactionTableModel();
    QCOMPARE(transactionTableModel->rowCount({}), COINBASE_MATURITY + 5);
    uint256 txid1 = SendCoins(*wallet.get(), sendCoinsDialog, CKeyID(), 5 * COIN, false /* rbf */);
    uint256 txid2 = SendCoins(*wallet.get(), sendCoinsDialog, CKeyID(), 10 * COIN, true /* rbf */);
    QCOMPARE(transactionTableModel->rowCount({}), COINBASE_MATURITY + 7);
    QVERIFY(FindTx(*transactionTableModel, txid1).isValid());
    QVERIFY(FindTx(*transactionTableModel, txid2).isValid());

    // Call bumpfee. Test disabled, canceled, enabled, then failing cases.
    // Deltacoin: Disable BumpFee tests
    // BumpFee(transactionView, txid1, true /* expect disabled */, "not BIP 125 replaceable" /* expected error */, false /* cancel */);
    // BumpFee(transactionView, txid2, false /* expect disabled */, {} /* expected error */, true /* cancel */);
    // BumpFee(transactionView, txid2, false /* expect disabled */, {} /* expected error */, false /* cancel */);
    // BumpFee(transactionView, txid2, true /* expect disabled */, "already bumped" /* expected error */, false /* cancel */);

    // Check current balance on OverviewPage
    OverviewPage overviewPage(platformStyle.get());
    overviewPage.setWalletModel(&walletModel);
    QLabel* balanceLabel = overviewPage.findChild<QLabel*>("labelBalance");
    QString balanceText = balanceLabel->text();
    int unit = walletModel.getOptionsModel()->getDisplayUnit();
    CAmount balance = walletModel.wallet().getBalance();
    QString balanceComparison = BitcoinUnits::formatWithUnit(unit, balance, false, BitcoinUnits::separatorAlways);
    QCOMPARE(balanceText, balanceComparison);
    // Display privacy never changes wallet balances and survives new overview
    // construction. It also propagates to another open wallet overview.
    QToolButton *privacy = overviewPage.findChild<QToolButton*>("overviewPrivacyButton");
    QVERIFY(privacy);
    QVERIFY(!privacy->isChecked());
    privacy->click();
    QVERIFY(privacy->isChecked());
    QCOMPARE(balanceLabel->text(), QString(6, QChar(0x2022)));
    QVERIFY(overviewPage.findChild<QListView*>("listTransactions")->isHidden());
    QCOMPARE(walletModel.wallet().getBalance(), balance);
    overviewPage.setBalance(walletModel.wallet().getBalances());
    QCOMPARE(balanceLabel->text(), QString(6, QChar(0x2022)));
    {
        OverviewPage secondOverview(platformStyle.get());
        secondOverview.setWalletModel(&walletModel);
        QToolButton *secondPrivacy = secondOverview.findChild<QToolButton*>("overviewPrivacyButton");
        QVERIFY(secondPrivacy && secondPrivacy->isChecked());
        QCOMPARE(secondOverview.findChild<QLabel*>("labelBalance")->text(), QString(6, QChar(0x2022)));
        privacy->click();
        QVERIFY(!secondPrivacy->isChecked());
        QCOMPARE(secondOverview.findChild<QLabel*>("labelBalance")->text(), balanceComparison);
    }
    QCOMPARE(balanceLabel->text(), balanceComparison);
    // Inline current-price decoration must not alter numeric/copy/export roles.
    const QModelIndex amountIndex = transactionTableModel->index(0,TransactionTableModel::Amount);
    const QVariant rawAmount = amountIndex.data(TransactionTableModel::AmountRole);
    const QVariant editAmount = amountIndex.data(Qt::EditRole);
    const QVariant copyAmount = amountIndex.data(TransactionTableModel::FormattedAmountRole);
    QVERIFY(rawAmount.isValid() && copyAmount.isValid());
    QVERIFY(amountIndex.data(TransactionTableModel::CoinAmountWithUnitRole).toString().contains("DECO"));
    QVERIFY(amountIndex.data(TransactionTableModel::CurrentCashEstimateRole).toString().isEmpty());
    QTest::qWait(1100); // Price refresh can repaint without changing coin roles.
    QCOMPARE(amountIndex.data(TransactionTableModel::AmountRole),rawAmount);
    QCOMPARE(amountIndex.data(Qt::EditRole),editAmount);
    QCOMPARE(amountIndex.data(TransactionTableModel::FormattedAmountRole),copyAmount);

    QVERIFY(!overviewPage.findChild<QListView*>("listTransactions")->isHidden());
    QVERIFY(!QSettings().value("walletOverviewPrivacy").toBool());
    QCOMPARE(walletModel.wallet().getBalance(), balance);


    // Check Request Payment button
    ReceiveCoinsDialog receiveCoinsDialog(platformStyle.get());
    receiveCoinsDialog.setModel(&walletModel);
    RecentRequestsTableModel* requestTableModel = walletModel.getRecentRequestsTableModel();

    // Label input
    QLineEdit* labelInput = receiveCoinsDialog.findChild<QLineEdit*>("reqLabel");
    labelInput->setText("TEST_LABEL_1");

    // Amount input
    BitcoinAmountField* amountInput = receiveCoinsDialog.findChild<BitcoinAmountField*>("reqAmount");
    amountInput->setValue(1);

    // Message input
    QLineEdit* messageInput = receiveCoinsDialog.findChild<QLineEdit*>("reqMessage");
    messageInput->setText("TEST_MESSAGE_1");
    int initialRowCount = requestTableModel->rowCount({});
    QPushButton* requestPaymentButton = receiveCoinsDialog.findChild<QPushButton*>("receiveButton");
    requestPaymentButton->click();
    for (QWidget* widget : QApplication::topLevelWidgets()) {
        if (widget->inherits("ReceiveRequestDialog")) {
            ReceiveRequestDialog* receiveRequestDialog = qobject_cast<ReceiveRequestDialog*>(widget);
            QTextEdit* rlist = receiveRequestDialog->QObject::findChild<QTextEdit*>("outUri");
            QString paymentText = rlist->toPlainText();
            QStringList paymentTextList = paymentText.split('\n');
            QCOMPARE(paymentTextList.at(0), QString("Payment information"));
            QVERIFY(paymentTextList.at(1).indexOf(QString("URI: deltacoin:")) != -1);
            QVERIFY(paymentTextList.at(2).indexOf(QString("Address:")) != -1);
            QCOMPARE(paymentTextList.at(3), QString("Amount: 0.00000001 ") + QString::fromStdString(CURRENCY_UNIT));
            QCOMPARE(paymentTextList.at(4), QString("Label: TEST_LABEL_1"));
            QCOMPARE(paymentTextList.at(5), QString("Message: TEST_MESSAGE_1"));
        }
    }

    // Clear button
    QPushButton* clearButton = receiveCoinsDialog.findChild<QPushButton*>("clearButton");
    clearButton->click();
    QCOMPARE(labelInput->text(), QString(""));
    QCOMPARE(amountInput->value(), CAmount(0));
    QCOMPARE(messageInput->text(), QString(""));

    // Check addition to history
    int currentRowCount = requestTableModel->rowCount({});
    QCOMPARE(currentRowCount, initialRowCount+1);

    // Check Remove button
    QTableView* table = receiveCoinsDialog.findChild<QTableView*>("recentRequestsView");
    table->selectRow(currentRowCount-1);
    QPushButton* removeRequestButton = receiveCoinsDialog.findChild<QPushButton*>("removeRequestButton");
    removeRequestButton->click();
    QCOMPARE(requestTableModel->rowCount({}), currentRowCount-1);
}

} // namespace

void WalletTests::walletTests()
{
#ifdef Q_OS_MAC
    if (QApplication::platformName() == "minimal") {
        // Disable for mac on "minimal" platform to avoid crashes inside the Qt
        // framework when it tries to look up unimplemented cocoa functions,
        // and fails to handle returned nulls
        // (https://bugreports.qt.io/browse/QTBUG-49686).
        QWARN("Skipping WalletTests on mac build with 'minimal' platform set due to Qt bugs. To run AppTests, invoke "
              "with 'test_bitcoin-qt -platform cocoa' on mac, or else use a linux or windows build.");
        return;
    }
#endif
    TestStakeTransactionRecord();
    TestStakeOutputSplitting();
    TestGUI();
}
