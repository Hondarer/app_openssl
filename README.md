# OpenSSL

作業前に [作業規則](AGENTS.md) を確認してください。

このリポジトリ (ディレクトリ) は [c-modernization-kit](https://github.com/Hondarer/c-modernization-kit) の `app/openssl` として管理される、個別アプリです。  
[OpenSSL](https://www.openssl.org/) を makefw からビルドするためのラッパーを提供します。  
c-modernization-kit のワークスペース内 (`framework/makefw` 等と組み合わせた make ビルド環境) で利用することを前提としたアプリであり、本ディレクトリ単体ではビルドできません。

## 提供する機能

OpenSSL 3.5.10 の libcrypto と libssl を、共有ライブラリとして取り込みます。  
openssl コマンドとマニュアルは作りません。

Table: 環境別の OpenSSL 共有ライブラリとリンク指定

| 環境 | 実行時に使うファイル | リンク時に使うファイル | リンク指定 |
|---|---|---|---|
| Linux/GCC | `prod/lib/libssl_app.so.3`、`prod/lib/libcrypto_app.so.3` | `libssl_app.so`、`libcrypto_app.so` (シンボリック リンク) | `LIBS += ssl_app crypto_app` |
| Windows/MSVC | `prod/lib/libssl-3-x64_app.dll`、`prod/lib/libcrypto-3-x64_app.dll` | `libssl_app.lib`、`libcrypto_app.lib` (import library) | `LIBS += ssl_app crypto_app` |

静的ライブラリは配置しません。  
OS にインストールされた OpenSSL の置き換えは行いません。  
TLS 1.3 と DTLS 1.2、アセンブラー実装は有効です。

### 採用する系列

OpenSSL は、長期サポート (LTS) の 3.5 系を使います。  
LTS の系列は 5 年間サポートされ、その間は API と ABI の互換性を保ったまま、セキュリティ修正を受け取れます。  
新しい系列が公開されていても、LTS でなければ採用しません。

Table: OpenSSL の系列とサポートの終了日

| 系列 | LTS | サポートの終了日 |
|---|---|---|
| 3.5 | はい | 2030-04-08 |
| 4.0 | いいえ | 2027-05-14 |
| 4.1 | いいえ | 2027-11-23 |

LTS でない系列は、サポートの期間が 13 か月と短く、系列を移る作業を繰り返すことになります。  
メジャー バージョンが変わると、共有ライブラリの名前が変わり、利用側の app の修正も必要です。

次の LTS の系列が公開されたら、3.5 系のサポートの終了日までに移行します。  
LTS の系列は 2 年ごとの 4 月に公開されます。  
サポートの方針と終了日は、[OpenSSL のリリース方針](https://openssl-library.org/policies/releasestrat/) で確認できます。

### ライブラリの名前

第三者管理ライブラリは、OS やほかの製品の同名ライブラリと区別するため、名前に接尾辞 `_app` を付けます。  
OpenSSL では、Configure のターゲット定義の [`shlib_variant`](https://github.com/openssl/openssl/blob/openssl-3.5.10/Configurations/README.md) に `_app` を指定します。  
この指定は、次の 3 つに反映されます。

- 共有ライブラリのファイル名
- SONAME (Linux)
- シンボル バージョン (Linux)。`OPENSSL_3.0.0` が `OPENSSL_APP_3.0.0` になります。

Linux では、ライブラリ名が違っても関数名はプロセス全体で 1 つの名前空間に入ります。  
シンボル バージョンが変わることで、このライブラリを使う呼び出しと、OS の OpenSSL を使う呼び出しが、同じプロセスの中でも互いに混ざりません。

共有ライブラリの名前のうち、版の番号 (Linux の `.3`、Windows の `-3-x64`) は OpenSSL のビルドが決めます。  
OpenSSL のビルドが作るリンク用のファイル名 (`libcrypto.so`、`libcrypto.lib`) には `_app` が付かないため、ビルド スクリプトが配置のときに名前を変えます。  
Windows の import library は、名前を変えても参照する DLL 名は変わりません。

### Configure のオプション

Configure には、[INSTALL.md](https://github.com/openssl/openssl/blob/openssl-3.5.10/INSTALL.md) に記載の次のオプションを渡します。

Table: Configure に渡す主なオプションと理由

| オプション | 理由 |
|---|---|
| `shared` | 共有ライブラリを作る |
| `no-autoload-config` | 初期化時に `openssl.cnf` を自動で読まない |
| `no-padlockeng` | VIA の CPU 専用の PadLock エンジンを作らない |

ターゲットは、OpenSSL のターゲット (`linux-x86_64` など) を継承して `shlib_variant` だけを追加した定義です。  
ビルド スクリプトが定義ファイルを `gen/shlib-variant.conf` に生成し、Configure の `--config` で渡します。

`no-autoload-config` を指定する理由は、設定ファイルの場所 (OPENSSLDIR) にビルドした場所の絶対パスが埋め込まれるためです。  
自動で読む設定にすると、配布先でそのパスを作れる利用者が、設定を差し込めます。  
証明書の既定の場所も同じパスを指すため、利用側は CA 証明書のファイルを明示して指定してください。

PadLock エンジンは、OpenSSL 3.0 で非推奨となった ENGINE API の機能です。  
GCC 14 で最適化すると、このエンジンのソースに誤った警告 (`-Wstringop-overflow`) が出ます。

### 利用方法

ほかの app から利用する場合は、その app の `appdeps.mk` に `APP_DEPS += openssl` を記載し、対象の `makepart.mk` にリンク指定を追加します。  
libcrypto だけを使う場合は `LIBS += crypto_app`、TLS を使う場合は `LIBS += ssl_app crypto_app` です。  
公開ヘッダーは system include として提供し、ソースでは `#include <openssl/ssl.h>` と書きます。  
`APP_DEPS` で取り込むと、Linux では `-isystem`、Windows では `/external:I` と `/external:W0` でヘッダーを参照します。  
この取り込み方では、testfw の警告オプション (Linux) と `/W4` (Windows) でも、公開ヘッダーとよく使うマクロの展開から警告は出ません。  
公開ヘッダーを通常の include パスで参照すると、Linux では構造体の詰め物の警告 (`-Wpadded`) が出ます。  
構造体の配置は ABI の一部であり、ヘッダーにパッチを当てずに system include で参照してください。  
Windows では、`<windows.h>` (`<wincrypt.h>`) と OpenSSL のヘッダーは、どちらを先に取り込んでも問題ありません。

実行時は、共有ライブラリを探索パスから解決します。  
ワークスペースの探索パス (Linux の `LD_LIBRARY_PATH`、Windows の `PATH`) には、`prod/lib` が含まれます。  
利用側の成果物を配布する場合は、実行時に使うファイル (`libcrypto_app.so.3` など) を同梱してください。

OpenSSL のプロバイダー モジュール (`legacy` など) とエンジンは配置しません。  
既定のプロバイダーは libcrypto に含まれます。

Windows の共有ライブラリは、CRT を `/MD` でリンクします ([`Configurations/10-main.conf`](https://github.com/openssl/openssl/blob/openssl-3.5.10/Configurations/10-main.conf))。  
Windows で OpenSSL をリンクする app は、CRT の設定 (`MSVC_CRT`) をこれに合わせてください。

## 単体テスト用のモック

OpenSSL の関数の失敗を単体テストで注入するため、Google Mock に対応したモックを提供します。  
テスト対象のソースが取り込む OpenSSL のヘッダーを差し替え、呼び出しをマクロで mock 関数へ置き換えます。  
この方式により、mock 関数は呼び出し元のファイル名、行番号、関数名を受け取ります。

Table: モックの構成

| パス | 内容 |
|---|---|
| `test/include/mock_openssl.h` | `Mock_openssl` クラスと mock 関数の宣言、置換マクロ、実ライブラリの名前 |
| `test/include_override/openssl/` | 実ヘッダーを取り込んだ後に置換マクロを定義する override ヘッダー |
| `test/libsrc/mock_openssl/` | mock 関数の実装。`test/lib/` に mock ライブラリ `mock_openssl` を作る |

makefw は、テストする app と依存先の app の `test/include_override/` を、テスト対象 (`TEST_SRCS`) のコンパイルだけに追加します。  
このため、`APP_DEPS` で openssl を取り込んだ app のテスト対象は、対象の OpenSSL ヘッダーを取り込むと置き換えの対象になります。  
テスト コードとモック本体は置き換えません。

### リンクと実委譲

テストの `makepart.mk` には `LIBS += mock_openssl` を指定します。  
`ssl_app` と `crypto_app` は同時にリンクしません。

```cpp
#include <mock_openssl.h>

NiceMock<Mock_openssl> mock_openssl;
EXPECT_CALL(mock_openssl, RAND_bytes(_, _, _, _, _)).WillOnce(Return(0));
```

モックを生成しない場合と、個別の動作を設定していない場合は、OpenSSL の実関数へ委譲します。  
実関数は、関数の提供元に応じて `mock_openssl.h` の `kLibCryptoName` または `kLibSslName` を実行時に読み込んで解決します。  
libcrypto は Linux では `libcrypto_app.so.3`、Windows では `libcrypto-3-x64_app.dll`、libssl は Linux では `libssl_app.so.3`、Windows では `libssl-3-x64_app.dll` です。  
ライブラリまたは関数を解決できない場合は、理由を標準エラーへ出力して終了します。

mock 関数の先頭 3 引数は、呼び出し元のファイル名、行番号、関数名です。  
同時に生成できる `Mock_openssl` は 1 個です。

### 置き換える関数

テスト対象は実ライブラリをリンクしないため、テスト対象が呼ぶ OpenSSL の関数は、失敗を注入しない関数も含めてすべて置き換えます。  
置き換える関数は次のとおりです。

- `EVP_CIPHER_CTX_new`、`EVP_CIPHER_CTX_free`、`EVP_CIPHER_CTX_ctrl`
- `EVP_EncryptInit_ex`、`EVP_EncryptUpdate`、`EVP_EncryptFinal_ex`
- `EVP_DecryptInit_ex`、`EVP_DecryptUpdate`、`EVP_DecryptFinal_ex`
- `EVP_MD_CTX_new`、`EVP_MD_CTX_free`
- `EVP_DigestInit_ex`、`EVP_DigestUpdate`、`EVP_DigestFinal_ex`
- `EVP_aes_256_gcm`、`EVP_sha256`
- `RAND_bytes`
- `TLS_method`、`DTLS_method`、`SSL_CTX_new`
- `SSL_CTX_free`、`SSL_CTX_set_options`、`SSL_CTX_ctrl`
- `SSL_CTX_set_cipher_list`、`SSL_CTX_set_ciphersuites`、`SSL_CTX_set_num_tickets`
- `SSL_CTX_set_verify`、`SSL_CTX_set_cert_verify_callback`、`SSL_CTX_set_default_passwd_cb`
- `SSL_CTX_use_certificate`、`SSL_CTX_use_certificate_chain_file`、`SSL_CTX_use_PrivateKey`
- `SSL_CTX_use_PrivateKey_file`、`SSL_CTX_check_private_key`
- `SSL_CTX_load_verify_locations`、`SSL_CTX_get_cert_store`、`SSL_new`
- `SSL_free`、`SSL_set_bio`、`SSL_set_ex_data`
- `SSL_get_ex_data`、`SSL_get_ex_data_X509_STORE_CTX_idx`、`SSL_set_options`
- `SSL_ctrl` (`SSL_CTX_add_extra_chain_cert` の実体を含む)、`SSL_set_connect_state`、`SSL_set_accept_state`
- `SSL_do_handshake`、`SSL_read_ex`、`SSL_get_error`
- `SSL_get0_peer_certificate`、`SSL_get_event_timeout`、`SSL_export_keying_material`
- `BIO_new_file`、`BIO_new`、`BIO_free`
- `BIO_s_mem`、`BIO_s_secmem`、`BIO_s_dgram_mem`
- `BIO_ctrl` (`BIO_set_mem_eof_return` の実体を含む)、`BIO_ctrl_pending`、`BIO_write`、`BIO_read`
- `PEM_read_bio_X509`、`PEM_read_bio_X509_CRL`、`PEM_read_bio_PrivateKey`
- `EVP_PKEY_free`、`X509_free`、`X509_CRL_free`
- `X509_STORE_add_cert`、`X509_STORE_add_crl`、`X509_STORE_set_flags`
- `X509_get_ext_d2i`、`GENERAL_NAMES_free`、`OPENSSL_sk_num`
- `OPENSSL_sk_value`、`ASN1_STRING_length`、`ASN1_STRING_get0_data`
- `X509_STORE_CTX_get_ex_data`、`X509_STORE_CTX_get0_cert`、`X509_STORE_CTX_set_error`
- `X509_STORE_CTX_get_error`、`X509_verify_cert`、`X509_cmp_current_time`
- `X509_get0_notBefore`、`X509_get0_notAfter`、`X509_cmp`
- `SSL_CTX_set_cert_store`、`SSL_is_server`、`SSL_get_security_level`
- `SSL_get0_param`、`SSL_get_peer_cert_chain`、`X509_STORE_new`
- `X509_STORE_free`、`X509_STORE_get1_all_certs`、`OPENSSL_sk_free`
- `X509_STORE_CTX_new`、`X509_STORE_CTX_free`、`X509_STORE_CTX_init`
- `X509_STORE_CTX_set_default`、`X509_STORE_CTX_get0_param`、`X509_VERIFY_PARAM_set1`
- `X509_VERIFY_PARAM_set_auth_level`、`X509_CRL_get0_nextUpdate`、`X509_cmp_time`
- `ASN1_TIME_compare`、`ASN1_STRING_dup`、`ASN1_TIME_free`
- `SSL_CTX_get0_certificate`、`X509_STORE_CTX_get0_chain`、`i2d_X509`
- `ERR_clear_error`、`ERR_get_error`、`ERR_peek_last_error`、`ERR_reason_error_string`

認証で使用する関数の宣言、実委譲、ラッパー、`MOCK_METHOD`、`ON_CALL` は `test/include/mock_openssl_auth_api_table.h` から展開します。

OpenSSL の公開関数は libcrypto と libssl を合わせて約 6,500 個あるため、ワークスペースの app が使う関数だけを対象にします。  
一覧にない関数をテスト対象が呼ぶと、テストのリンクが未解決シンボルで失敗します。  
その場合は、次の箇所へ関数を追加します。

- `mock_openssl.h` の mock 関数の宣言、置換マクロ、`delegate_real_<関数名>` の宣言、`MOCK_METHOD`
- `mock_openssl.cc` の `ON_CALL`
- 関数ごとの `mock_<関数名>.cc`
- この README.md の一覧

対象の関数を宣言するヘッダーが未登録の場合は、override ヘッダーを追加します。  
override ヘッダーは、置換マクロを定義する前に、mock が対象とする実ヘッダーをすべて取り込みます。  
置換マクロの定義後に実ヘッダーが取り込まれると、関数宣言がマクロで書き換えられるためです。  
実ヘッダーの取り込みには、Linux では `#include_next` を、Windows では include パスからの相対パス (`<../include/openssl/evp.h>`) を使います。  
override ヘッダーを新設した場合は、既存の依存ファイル (`.d`) に反映されないため、影響するテストの `obj/` を削除してから再ビルドしてください。

### 制約

- 関数形式マクロによる置き換えは、関数を関数ポインターとして渡す使い方には効きません。その場合は実関数への参照が残り、リンクが未解決になります。
- テスト コード自身は置き換えの対象外です。テスト コードから OpenSSL の関数を呼ぶ場合は、`mock_<関数名>` を呼びます。

## ビルドと更新

```sh
make -C app/openssl
python3 -X warn_default_encoding -W error::EncodingWarning app/openssl/bin_test/test_build_openssl.py
```

`packages/` の公式アーカイブを `gen/` へ展開し、OpenSSL 自身の Configure と make (Windows では nmake) でビルドします。  
公開ヘッダーを `prod/include/openssl/`、共有ライブラリを `prod/lib/`、ライセンス文を `prod/libsrc/openssl/LICENSE.txt` に配置します。  
展開先、オブジェクト、Configure とビルドのログ、配置物は Git 管理対象外です。  
アセンブルは OpenSSL 自身のビルドが行い、makefw にはアセンブラーの規則を追加しません。

OpenSSL 本体にはパッチを当てません。  
ビルドの設定は、`bin_internal/build_openssl.py` が Configure へ渡す引数で行います。  
Windows では、OpenSSL の公式の設定 (`/W3`) でも出る本体由来の警告 (C4267、C4244、C4133、C4334、C4319) を、内容を確認したうえで Configure の引数で抑制します。  
日本語環境で UTF-8 のソースを読むときの警告 (C4819) は、抑制せずに `-source-charset:utf-8` で読み方を正します。  
Linux のビルドでは警告は出ません。

ワークスペースの配置先が半角空白を含んでいても、Linux と Windows でビルドできます。  
`--prefix` と `--openssldir` は空白を含んだ絶対パスで渡し、追加の設定ファイル (`--config`) は Configure の作業ディレクトリからの相対パスで渡します。  
OpenSSL の Linux 向けの Makefile が、`--config` のファイルを依存先に引用なしで書き出すためです。  
空白を含む配置先でのビルドは、makefw の空白の試験の対象外です。

アーカイブ、ビルド スクリプト、Configure の引数が変わらず、配置物がそろっている場合は、ビルドを省略します。  
`CONFIG=Debug` のときだけ Configure に `--debug` を渡し、`RelWithDebInfo` と `Release` は OpenSSL のリリース設定を使います。  
パッケージの取得元、ハッシュ、更新手順は [packages/README.md](packages/README.md) を参照してください。

### ビルドに必要なツール

Configure と、アセンブラー ソースの生成には Perl が必要です。

Table: 環境別の OpenSSL のビルドに必要なツール

| 環境 | ツール |
|---|---|
| Linux | GCC、GNU アセンブラー、make、Perl 5.10 以上 (`FindBin`、`IPC::Cmd`、`Time::Piece` を含む) |
| Windows | Visual Studio の C/C++ ビルド ツール (`cl`、`nmake`、`lib`)、NASM 2.13.3 以上、`strawberry-perl` |

RPM 系の Linux では、`perl` パッケージだけでは Perl のモジュールが足りないため、`perl-core` を導入します ([NOTES-PERL.md](https://github.com/openssl/openssl/blob/openssl-3.5.10/NOTES-PERL.md))。  
個別に導入する場合は `perl-IPC-Cmd` と `perl-Time-Piece` を入れ、EL9 以降は `perl-FindBin` も入れます。

Windows の Configure には、`osname` が `MSWin32` となる Perl が必要です ([NOTES-WINDOWS.md](https://github.com/openssl/openssl/blob/openssl-3.5.10/NOTES-WINDOWS.md))。  
Git 付属の Perl (`msys`) は使えません。  
PowerShell では、次のコマンドで `MSWin32` と表示されることを確認します。  
二重引用符では `$Config` が PowerShell の変数として展開されるため、単一引用符で囲みます。

```powershell
strawberry-perl -MConfig -e 'print $Config{osname}'
```

ビルド スクリプトは PATH から `strawberry-perl` を探して Configure を起動します。  
[devbin-win](https://github.com/Hondarer/devbin-win) の Strawberry Perl を導入すると、`perl.exe` が `strawberry-perl.exe` に改名され、PATH の後段に追加されます。  
`perl` で起動するものは Git 付属の Perl のまま変わりません。  
Configure は起動した Perl の絶対パスを Makefile に記録するため、以降の nmake も同じ Perl を使います。

Windows の対象は x64 の `VC-WIN64A` です。  
nmake は並列ビルドができないため、Windows のビルドは Linux より時間がかかります。  
Linux の make は、親の make にジョブ サーバーがあれば同じジョブ枠を共有し、無い場合は親の `-jN` または CPU 数で並列にビルドします。

## ライセンス

OpenSSL 本体のライセンスは、アーカイブ内の `LICENSE.txt` (Apache License 2.0) が正本です。  
ビルド後は `prod/libsrc/openssl/LICENSE.txt` でも参照できます。  
アーカイブに NOTICE ファイルはありません。  
共有ライブラリを同梱して配布する場合は、このライセンス文を添付し、本体の著作権表示とライセンス条件を維持してください。  
app 直下の `LICENSE` は、手動作成したラッパー部分に適用します。
