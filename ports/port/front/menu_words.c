/*
 * menu_words.c  The menus' words in Japanese (UTF-8), found by their English
 */

#include <stdio.h>
#include <string.h>

#include "front.h"
#include "menu_words.h"

static const char* const ja[][2] = {
    /* keys, and what they do */
    { "UP/DOWN", "上下" }, { "LEFT/RIGHT", "左右" },
    { "BACK", "戻る" }, { "CHOOSE", "選択" }, { "SELECT", "決定" }, { "CHANGE", "変更" },
    { "KEEP PLAYING", "ゲームを続ける" },
    { "STOP", "やめる" }, { "HOST", "募集する" }, { "JOIN", "参加する" }, { "NEXT", "次へ" },
    { "CANCEL", "キャンセル" },
    { "TRY AGAIN", "もう一度" }, { "DONE", "閉じる" }, { "PAGE", "ページ" }, { "LETTER", "文字" }, { "MOVE", "移動" },
    { "TAKE ONE BACK", "1つ消す" }, { "USE THIS PC'S BROWSER", "このPCのブラウザで開く" }, { "COPY", "コピー" },
    { "PASTE", "貼り付け" },
    { "ENTER", "決定" },
    /* the lobby */
    { "PLAY ONLINE", "オンライン対戦" },
    { "SCAN THIS WITH", "スマートフォンで" }, { "YOUR PHONE TO", "読み取って" }, { "SIGN IN", "ログイン" },
    { "OR OPEN", "または次のページで" },
    { "AND TYPE", "コードを入力" }, { "ONLY ONCE ON", "この機器では" }, { "THIS DEVICE", "最初の一度だけです" },
    { "HOST A GAME", "対戦相手を募集" }, { "STOP HOSTING", "募集をやめる" },
    { "WAITING FOR A PLAYER", "対戦相手を待っています" },
    { "PRIVATE LOBBY", "プライベート" }, { "CODE %s", "コード %s" },
    { "MAKE ONE, OR JOIN A FRIEND'S", "作成する、または友達のロビーに参加" },
    { "PLAYERS", "プレイヤー" }, { "PLAYERS (%d OF %d)", "プレイヤー (%d/%d)" },
    { "NOBODY ELSE IS HERE YET", "まだ誰もいません" },
    { "GIVE YOUR FRIENDS THE CODE OR THE COMBO", "友達にコードかコンボを教えてください" },
    { "YOU CAN KEEP PLAYING WHILE YOU WAIT", "待っている間もゲームを続けられます" },
    { "HOST A GAME, AND KEEP PLAYING WHILE YOU WAIT", "募集すると、ゲームを続けながら待てます" },
    { "HOSTING", "募集中" }, { "IDLE", "待機中" }, { "BUSY", "取込中" }, { "PLAYING", "対戦中" },
    { "IGNORED", "無視中" },
    { "ROLLBACK", "ロールバック" }, { "DELAY", "ディレイ方式" },
    { "YOUR SETTINGS", "設定" }, { "MODE", "通信方式" }, { "INPUT DELAY", "入力遅延" },
    { "CHALLENGES", "対戦の申し込み" }, { "CONNECTION", "接続" },
    { "ON", "オン" }, { "OFF", "オフ" }, { "DIRECT", "直接" }, { "RELAY", "中継" },
    { "AUTO", "自動" }, { "AUTO (PREFER DELAY)", "自動（遅延優先）" },
    { "AUTO (PREFER ROLLBACK)", "自動（ロールバック優先）" },
    { "BEST FOR ONLINE PLAY", "オンライン対戦におすすめです" },
    { "FOR A WIRED LAN. BOTH PLAYERS GET IT", "有線LAN向けです。2人とも同じ方式になります" },
    { "SET FROM THE PING BEFORE EACH ROUND", "ラウンドごとにPINGに合わせて決めます" },
    { "MORE DELAY, FEWER CORRECTIONS", "遅延は増え、巻き戻しは減ります" },
    { "LESS DELAY, MORE CORRECTIONS", "遅延は減り、巻き戻しは増えます" },
    { "BOTH PLAYERS GET THE LONGER DELAY", "2人とも長い方の遅延になります" },
    { "ALWAYS %s FRAMES (ABOUT %d MS)", "常に%sフレーム（約%dミリ秒）" },
    { "OTHERS CAN ASK YOU TO PLAY WHEN YOU'RE NOT HOSTING", "募集していない時も、対戦を申し込まれます" },
    { "YOU SHOW AS BUSY UNLESS YOU HOST", "募集していない時は「取込中」と表示されます" },
    { "IF THEY CHOSE DIRECT TOO, YOU SEE EACH OTHER'S IP", "相手も直接なら、お互いのIPアドレスが見えます" },
    { "PLAYERS CAN'T SEE YOUR IP ADDRESS", "相手にIPアドレスは見えません" },
    { "MAKE ONE", "ロビーを作る" }, { "ENTER A CODE", "コードを入力" }, { "ENTER A COMBO", "コンボを入力" },
    { "LEAVE THIS LOBBY", "ロビーから出る" },
    { "YOUR FRIEND'S CODE", "友達のコード" }, { "UP/DOWN LETTER   LEFT/RIGHT MOVE", "上下 文字   左右 移動" },
    { "OR TYPE IT, OR CTRL+V TO PASTE", "キーボードかCTRL+Vでも入力できます" },
    { "YOUR FRIEND'S COMBO", "友達のコンボ" },
    { "THAT'S NOT A LOBBY'S COMBO. TRY AGAIN", "ロビーのコンボではありません。もう一度どうぞ" },
    { "USE THE BUTTONS YOU PLAY WITH", "普段のボタンで入力してください" },
    { "UP, DOWN, LEFT, RIGHT, PUNCHES, KICKS", "上下左右、パンチ、キック" },
    { "FRIENDS JOIN WITH THE CODE OR THE COMBO", "友達はコードかコンボで参加できます" },
    { "JUST FOR YOU AND YOUR FRIENDS:", "友達だけのロビーです" },
    { "ONLY PLAYERS WITH ITS CODE CAN JOIN", "コードを知っている人だけが参加できます" },
    { "CTRL+C COPIES BOTH", "CTRL+Cで両方コピー" },
    { "PLAY", "対戦する" }, { "NOT NOW", "今はしない" }, { "CHALLENGE", "対戦を申し込む" },
    { "IGNORE THIS SESSION", "今回だけ無視" },
    { "IGNORE FOREVER", "ずっと無視" }, { "STOP IGNORING", "無視をやめる" },
    { "FROM %s WANTS TO PLAY", "%sのプレイヤーから対戦の申し込み" }, { "%sWANTS TO PLAY", "%s対戦の申し込みです" },
    { "EUROPE", "ヨーロッパ" }, { "N AMERICA", "北米" }, { "S AMERICA", "南米" }, { "ASIA", "アジア" },
    { "OCEANIA", "オセアニア" }, { "AFRICA", "アフリカ" },
    { "PLAY ENDS YOUR CURRENT GAME", "対戦すると、今のゲームは終わります" },
    { "YOU NEED TO UPDATE (THEY HAVE %.10s)", "アップデートが必要です（相手は%.10s）" },
    { "THEY NEED TO UPDATE (THEY HAVE %.10s)", "相手側のアップデートが必要です（相手は%.10s）" },
    { "NEEDS THE SAME VERSION (THEIRS: %.10s)", "同じバージョンが必要です（相手は%.10s）" },
    { "%s, %s, %s", "%s、%s、%s" },
    { "CHALLENGING", "対戦を申し込んでいます" }, { "JOINING", "参加しています" },
    { "WAITING FOR THEM TO SAY YES", "相手の返事を待っています" },
    { "STARTING", "対戦を始めます" }, { "CONNECTING", "接続しています" },
    { "PING: RELAY (DIRECT)", "PING: 中継 (直接)" }, { "PING: RELAY ~%dMS (DIRECT ~%dMS)", "PING: 中継 ~%dMS (直接 ~%dMS)" },
    { "MUCH LOWER PING IF YOU BOTH CHOOSE DIRECT", "お互いに直接を選ぶと、PINGがずっと低くなります" },
    { "MUCH LOWER PING IF THEY CHOOSE DIRECT TOO", "相手も直接を選ぶと、PINGがずっと低くなります" },
    { "DIRECT SHOWS YOU EACH OTHER'S IP ADDRESS", "直接だと、お互いのIPアドレスが見えます" },
    { "THEY CHOSE DIRECT: MUCH LOWER PING", "相手は直接を希望。PINGがずっと低くなります" },
    { "THEY CHOSE DIRECT", "相手は直接接続を希望しています" }, { "YOU BOTH CHOSE DIRECT", "お互いに直接を選んでいます" },
    { "JOIN DIRECT", "直接接続で参加" }, { "CHALLENGE DIRECT", "直接接続で申し込む" },
    { "PLAY DIRECT", "直接接続で対戦" }, { "PLAY BY RELAY", "中継で対戦" },
    { "THE RELAY IS OFF", "中継サーバーは停止中です" },
    { "ASKING THEM TO PLAY DIRECTLY", "直接接続でよいか、相手に確認しています" },
    { "THE RELAY IS OFF. PLAY DIRECTLY?", "中継サーバーは停止中です。直接接続しますか？" },
    { "YOU'LL SEE EACH OTHER'S IP ADDRESS", "お互いのIPアドレスが見えます" }, { "DON'T PLAY", "対戦しない" },
    { "PLAY DIRECTLY", "直接接続で対戦" },
    { "IT ONLY GOES AHEAD IF THEY SAY YES TOO", "相手も同意した場合だけ対戦が始まります" },
    { "Connection lost. Trying again", "接続が切れました。再接続しています" },
    { "Couldn't reach the lobby", "ロビーに接続できませんでした" },
    { "Code and combo copied", "コードとコンボをコピーしました" },
    { "They're busy. Try again soon", "相手は取込中です。少し待ってからどうぞ" },
    /* the F1 menu's NETPLAY tab */
    { "CONTROLS", "操作" }, { "SETTINGS", "設定" }, { "DISPLAY", "画面" }, { "NETPLAY", "ネット対戦" },
    { "SHOW STATS", "対戦中の表示" },
    { "NONE", "なし" }, { "NAMES", "名前" }, { "NAMES AND PING", "名前とPING" }, { "ALL", "すべて" },
    { "FIND SOMEONE TO PLAY", "ロビーで対戦相手を探します" },
    /* connecting */
    { "CONNECTING...", "接続しています…" },
    { "STILL TRYING. SOME ROUTERS BLOCK THIS.", "接続中です。ルーターによっては繋がりません。" },
    { "STILL TRYING. SOME ROUTERS BLOCK DIRECT PLAY.", "接続中です。ルーターによっては直接接続できません。" },
    { "THE RELAY CAN HELP: CANCEL, THEN PLAY BY RELAY.", "うまくいかない時は、中継で対戦してください。" },
    { "CONNECTING TO", "接続しています" }, { "BOTH NEED THE SAME RELEASE", "2人とも同じバージョンが必要です" },
    { "STILL TRYING. SOME ROUTERS BLOCK THIS", "接続中です。ルーターによっては繋がりません" },
    { "BOTH NEED THE SAME RELEASE.", "2人とも同じバージョンが必要です。" }, { "YOUR CODE", "あなたのコード" },
    { "GETTING IT...", "取得しています…" },
    { "NONE (NET_STUN IS OFF)", "なし（NET_STUNがオフ）" },
    { "THEIR CODE, IF THEY CAN'T JOIN", "相手が参加できない時は、相手のコード" },
    { "YOUR CODE, IF THE HOST ASKS", "あなたのコード（相手に聞かれたら）" },
    { "A PLAYER HERE HAS ANOTHER VERSION.", "バージョンの違うプレイヤーがいます。" },
    { "A GAME HERE RUNS ANOTHER VERSION.", "バージョンの違うゲームがあります。" }, { "COPIED", "コピーしました" },
    { "LETTING THEM IN", "相手を通しています" },
    { "NOT A CODE", "コードではありません" }, { "BACK TO THE LOBBY", "ロビーに戻る" },
    { "BACK TO THE GAME", "ゲームに戻る" }, { "OK", "OK" },
    { "Waiting for the other player", "相手を待っています" },
    { "Looking for a game on this network", "同じネットワークのゲームを探しています" },
    { "Joining", "参加しています" },
    /* CONTROLS */
    { "PLAYER 1", "プレイヤー1" }, { "PLAYER 2", "プレイヤー2" }, { "NO CONTROLLER", "コントローラーなし" },
    { "KEYS AND BUTTONS", "キーとボタン" },
    { "UP", "上" }, { "DOWN", "下" }, { "LEFT", "左" }, { "RIGHT", "右" }, { "LIGHT PUNCH", "弱パンチ" },
    { "MEDIUM PUNCH", "中パンチ" },
    { "HEAVY PUNCH", "強パンチ" }, { "LIGHT KICK", "弱キック" }, { "MEDIUM KICK", "中キック" },
    { "HEAVY KICK", "強キック" },
    { "START", "スタート" }, { "COIN", "コイン" }, { "DEFAULT CONTROLS", "初期設定に戻す" },
    { "PRESS A KEY OR BUTTON", "キーかボタンを押してください" },
    { "FINISH", "終了" }, { "SKIP", "飛ばす" }, { "PLAYER", "プレイヤー" }, { "SET FROM HERE", "ここから設定" },
    { "DEFAULT", "初期設定" },
    { "SKIP F2/HOLD BACK   FINISH ESC/HOLD START", "F2/BACK長押し 飛ばす   ESC/START長押し 終了" },
    /* DISPLAY */
    { "SCREEN", "画面" },
    { "SCALE", "拡大" }, { "FULL SCREEN", "フルスクリーン" },
    { "auto", "自動" },
    { "sharp", "くっきり" }, { "smooth", "なめらか" }, { "pixel", "ドット" },
    { "stretch", "引き伸ばし" },
    { "on", "オン" }, { "off", "オフ" },
    /* SOUND */
    { "SOUND", "音声" }, { "OUTPUT", "出力先" },
    { "VOLUME", "音量" }, { "default", "標準" },
    /* SETTINGS */
    { "GAME", "ゲーム" },
    { "TEST MENU", "テストメニュー" }, { "RESTART THE GAME", "ゲームを再起動" },
    { "RESTART TO TAKE THE CHANGES", "再起動して変更を反映" },
    { "UPDATES", "アップデート" }, { "REMIND ME", "お知らせ" }, { "WHEN THERE'S A NEW VERSION", "新しいバージョンが出た時" },
    { "SETTINGS: UPDATE NOW", "アップデート" }, { "CHECK NOW", "今すぐ確認" }, { "CHECKING...", "確認中…" },
    { "YOU HAVE THE LATEST", "最新版です" }, { "COULDN'T CHECK", "確認できませんでした" }, { "%s IS OUT", "%sが公開されています" },
    { "EXIT THE GAME", "ゲームを終了" },
    { "(NEW)", "（変更あり）" },
    { "F2  (ARCADE ONLY)", "F2（アーケード版のみ）" },
    /* the update's box */
    { "UPDATE", "アップデート" }, { "UPDATE NOW", "今すぐアップデート" }, { "LATER", "後で" }, { "DON'T REMIND ME", "今後知らせない" },
    { "OPEN THE PAGE", "ページを開く" }, { "CLOSE", "閉じる" },
    { "%s IS OUT. YOU HAVE %s.", "%sが公開されました。現在は%sです。" },
    { "UPDATE NOW DOWNLOADS AND INSTALLS IT, THEN RESTARTS THE GAME.",
      "「今すぐアップデート」でダウンロードとインストールを行い、ゲームを再起動します。" },
    { "THIS COPY CAN'T UPDATE ITSELF: %s.", "自動ではアップデートできません：%s。" },
    { "GET IT FROM THE RELEASES PAGE.", "リリースページからダウンロードしてください。" },
    { "%s WASN'T INSTALLED: %s.", "%sをインストールできませんでした：%s。" },
    { "NOTHING WAS CHANGED.", "何も変更されていません。" },
    { "%s IS INSTALLED. RESTARTING...", "%sをインストールしました。再起動します…" },
    { "no connection to GitHub", "GitHubに接続できません" }, { "it isn't signed yet", "まだ署名されていません" },
    { "its signature is wrong", "署名が正しくありません" },
    { "this build has no key to check an update with", "このビルドには確認用の鍵がありません" },
    { "it isn't running from its AppImage", "AppImageから起動していません" },
    { "its folder can't be written to", "フォルダーに書き込めません" }, { "no memory", "メモリ不足です" },
    /* the lobby's notes */
    { "That private lobby has closed", "そのロビーは閉じられました" },
    { "No private lobby has that code", "そのコードのロビーはありません" },
    { "Too many private lobbies are open. Try again later", "ロビーの数が上限です。後でもう一度どうぞ" },
    { "That private lobby is full", "そのロビーは満員です" },
    { "The lobby needs libcurl.so.4 on this system", "ロビーにはlibcurl.so.4が必要です" },
    { "You were away, so your game was closed", "操作がなかったため、募集を終了しました" },
    { "Both players need the same version", "2人とも同じバージョンが必要です" },
    { "They're not free now", "相手は今、対戦できません" },
    { "The private lobby was closed by its maker", "作成者がロビーを閉じました" },
    { "The private lobby closed: no matches for a while", "しばらく対戦がなく、ロビーが閉じられました" },
    { "Your account joined the lobby somewhere else", "別の場所で同じアカウントが接続しました" },
    { "This account is banned", "このアカウントは利用停止中です" },
    { "This device was signed out", "この機器はログアウトされました" },
    { "Your player name was changed. See your account page", "名前が変更されました。サイトをご覧ください" },
    { "Update the game to play online", "オンライン対戦にはゲームのアップデートが必要です" },
    { "The lobby closed the connection", "ロビーとの接続が切れました" },
    { "One of you has used up the relay for today", "本日の中継の利用上限に達しました" },
    { "The relay is off, and they don't want to play directly", "中継は停止中で、相手は直接接続を断りました" },
    { "Too many matches in a short time. Wait a few minutes.", "短時間の対戦が多すぎます。数分お待ちください。" },
    { "The other player left.", "相手が退出しました。" },
    { "The relay is off, and nobody answered in time", "中継は停止中で、時間内に返事がありませんでした" },
    { "The relay didn't answer. Try again.", "中継サーバーから応答がありません。もう一度お試しください。" },
    { "The other player didn't connect.", "相手が接続しませんでした。" },
    { "That code ran out", "コードの有効期限が切れました" },
    { "Too many tries. Wait a few minutes", "試行回数が多すぎます。数分お待ちください" },
    { "This player didn't agree to play directly", "相手が直接接続に同意しませんでした" },
    { "net_lobby isn't an address the lobby can use", "net_lobbyのアドレスが正しくありません" },
    { "There's no lobby code in that", "ロビーのコードが見つかりません" },
    /* why a match ended, or didn't start */
    { "The two sides run different versions of the game: both need the same release.",
      "ゲームのバージョンが違います。2人とも同じバージョンが必要です。" },
    { "The other side refused.", "相手に断られました。" },
    { "That game already has its second player.", "そのゲームにはすでに対戦相手がいます。" },
    { "The other side's settings could not be read.", "相手の設定を読み取れませんでした。" },
    { "The host's settings could not be read.", "ホストの設定を読み取れませんでした。" },
    { "The other side doesn't have the version you play.", "相手はあなたの版のゲームを持っていません。" },
    { "The two sides' netplay settings don't fit together.", "2人のネット対戦の設定が合いません。" },
    { "That code is old or not this game's: ask the host for its code again.",
      "コードが古いか、このゲームのものではありません。ホストにもう一度コードを聞いてください。" },
    { "The two games went out of step, so the match was stopped.", "ゲームの同期がずれたため、対戦を中止しました。" },
    { "One side's game data could not be read.", "片方のゲームデータを読み取れませんでした。" },
    { "The two sides' game data differ (another dump or version of the ROM or disc).",
      "2人のゲームデータが違います（ROMやディスクの版が別です）。" },
    { "The connection to the other player was lost.", "相手との接続が切れました。" },
    { "the relay couldn't be found.", "中継サーバーが見つかりません。" },
    { "the relay didn't answer.", "中継サーバーから応答がありません。" },
    { "the network could not be opened.", "ネットワークを使用できません。" },
    { "Netplay stopped: a state it needed wasn't kept. See the log.",
      "対戦を中止しました。詳しくはログをご覧ください。" },
    { "another game", "別のゲーム" },
    { "this network can't be searched for a game (no broadcast).", "このネットワークではゲームを探せません。" },
    /* this game's: a pad's buttons as its owner knows them */
    { "CROSS", "×" }, { "CIRCLE", "○" }, { "SQUARE", "□" }, { "TRIANGLE", "△" }, { "RESET", "初期設定" },
    /* the editions: short, for the lobby's list */
    { "edition: ARCADE", "AC版" }, { "edition: US", "北米版" }, { "edition: USA", "北米版" },
    { "edition: JAPAN", "日本版" }, { "edition: EUROPE", "欧州版" },
    { "BOTH NEED THE SAME EDITION (THEIRS: %s)", "同じ版のゲームが必要です（相手は%s）" },
    { "PLAYERS (%.0d%d)", "プレイヤー (%.0d%d)" },
    /* CONTROLS */
    { "CONTROLS: SELECT", "セレクト" }, { "AS THE OSD DEFINES IT", "OSDの設定どおり" }, { "PRESS A BUTTON", "ボタンを押してください" },
    { "EACH CONTROL IN TURN, DOWN TO THE LAST", "最後の項目まで 順番に設定します" },
    { "SKIP: HOLD SELECT   FINISH: HOLD START", "SELECT長押し 飛ばす   START長押し 終了" },
    /* DISPLAY and SOUND */
    { "RENDERER*", "レンダラー*" }, { "RESOLUTION", "解像度" }, { "FILTER", "フィルター" }, { "CRTC", "CRTC" },
    { "VSYNC*", "垂直同期*" }, { "SOUND*", "音声*" }, { "STEREO", "ステレオ" },
    { "exact", "正確" }, { "soft", "ソフト" }, { "fit", "最大" }, { "integer", "整数倍" }, { "merge", "合成" },
    { "linear", "なめらか" }, { "nearest", "くっきり" },
    { "  (GPU AND GL)", "（GPUとGLのみ）" }, { "  (SOFT ONLY)", "（ソフトのみ）" },
    { "always", "常にオン" }, { "as the game says", "ゲームの設定どおり" },
    /* SETTINGS */
    { "VERSION*", "バージョン*" }, { "MEMORY CARD", "メモリーカード" }, { "SETTINGS: DONE", "メニューを閉じる" },
    { "(PS2 ONLY)", "（PS2版のみ）" }, { "IMPORT A PCSX2 CARD...", "PCSX2のカードを取り込む" },
    { "F2   SERVICE: 9", "F2   サービス：9" }, { "* FROM THE NEXT START", "* 次に起動した時から変わります" },
    /* NETPLAY */
    { "group: PLAY", "対戦" }, { "NETPLAY: PLAY", "通信方式" }, { "NETPLAY: PLAYING", "対戦相手" },
    { "NETPLAY: HOST", "部屋を作る" }, { "SESSION", "対戦中" }, { "NEXT SESSION", "次の対戦" }, { "NETPLAY: DELAY", "入力遅延" },
    { "JOIN LAN", "LANで参加" }, { "JOIN COPIED", "コピーで参加" }, { "ROOM CODE", "ルームコード" },
    { "LEAVE THE SESSION", "対戦をやめる" }, { "PING", "PING" },
    { "ON PORT %d", "ポート%d" }, { "THEY JOIN WITH YOUR CODE", "相手はあなたのコードで参加" },
    { "THE FIRST HOST ON THIS NETWORK", "同じネットワークの最初のホスト" },
    { "COPY THE HOST'S CODE OR IP:PORT", "先にホストのコードかIPをコピー" },
    { "HOSTING, %s", "ホスト、%s" }, { "JOINED, %s", "参加中、%s" }, { "WAITING", "待っています" },
    { "%d MS, DELAY %d, %s", "%dミリ秒、遅延%d、%s" }, { "DELAY-BASED", "ディレイ方式" }, { "%s   COPY", "%s   コピー" },
    { "rollback", "ロールバック" }, { "delay", "ディレイ方式" }, { "auto_delay", "自動（遅延優先）" },
    { "auto_rollback", "自動（ロールバック優先）" },
    { "all", "すべて" }, { "ping", "名前とPING" }, { "names", "名前" },
    { "GETTING YOUR CODE...", "コードを取得しています…" },
    /* the update's */
    { "%s IS OUT: %s", "%s：%s" }, { "GET IT", "入手" }, { "GET IT OPENS THE RELEASES PAGE.", "「入手」でリリースページを開きます。" },
    { "UPDATE NOW OPENS THE RELEASES PAGE.", "「今すぐアップデート」でリリースページを開きます。" },
    { "DOWNLOADING %s: %d%%", "%sをダウンロードしています：%d%%" },
    { "a netplay session is on", "ネット対戦中です" }, { "stopped", "中止しました" },
    { "the connection to GitHub was lost", "GitHubとの接続が切れました" },
    { "libcurl.so.4 didn't start", "libcurl.so.4を開始できませんでした" },
    { "no libcurl.so.4 on this system", "libcurl.so.4がありません" },
    { "the package isn't a zip", "パッケージがzipではありません" }, { "the package isn't a .tar.gz", "パッケージが.tar.gzではありません" },
    { "the package's list of files is broken", "パッケージのファイル一覧が壊れています" },
    { "a name in the package is too long", "パッケージのファイル名が長すぎます" },
    { "the package has no cfj.exe", "パッケージにcfj.exeがありません" },
    { "the package has no AppImage", "パッケージにAppImageがありません" },
    { "no thread for it", "アップデートを開始できませんでした" }, { "the answer is too long", "GitHubの応答が長すぎます" },
    { "The other player left the game.", "相手が対戦をやめました。" },
    { "For a long distance, Auto (prefer delay) can make it steadier.",
      "遠い相手とは「自動（遅延優先）」にすると安定することがあります。" },
    { "the package is broken", "パッケージが壊れています" }, { "the package is cut short", "パッケージが途中で切れています" },
    { "the package won't unpack", "パッケージを展開できません" },
    /* the lobby's and netplay's */
    { "They have another edition of the game", "相手は別の版のゲームです" },
    { "no answer in a minute", "1分間、応答がありませんでした" },
    { "this system gives no random numbers.", "このシステムでは乱数を取得できません。" },
    { "This side couldn't go back to fix a frame, so the match was stopped. See the log.",
      "巻き戻しができなかったため、対戦を中止しました。詳しくはログをご覧ください。" },
    { "Capcom Fighting Jam (arcade)", "アーケード版" }, { "Capcom Fighting Evolution (US)", "北米版" },
    { "Capcom Fighting Jam (Japan)", "日本版" }, { "Capcom Fighting Evolution (Europe)", "欧州版" },
};

/* messages with something in them, one or two; the first that fits is used */
static const char* const said[][2] = {
    { "Netplay: %s", "ネット対戦：%s" },
    { "%s has another edition of the game", "%sは別の版のゲームです" },
    { "Their input stalled %s time (the longest %s s).", "相手の入力が%s回止まりました（%s秒）。" },
    { "Their input stalled %s times (the longest %s s).", "相手の入力が%s回止まりました（最長%s秒）。" },
    { "Their input paused briefly %s times.", "相手の入力が%s回、短く途切れました。" },
    { "the package has a file it shouldn't (%s)", "パッケージに不要なファイルがあります：%s" },
    { "the package has too many files, or one twice (%s)", "パッケージのファイルが多すぎるか、重複しています：%s" },
    { "a file in the package is broken (%s)", "パッケージのファイルが壊れています：%s" },
    { "%s is a folder here", "%sはフォルダーです" },
    { "%s can't play now", "%sは今、対戦できません" }, { "%s is in a match", "%sは対戦中です" },
    { "the relay %s is not an address (IP:PORT or NAME:PORT).", "中継サーバー%sのアドレスが正しくありません。" },
    { "%s is not a code or an address to join (IP:PORT).", "%sはコードでもアドレス（IP:PORT）でもありません。" },
    { "%s left the match", "%sが対戦をやめました" }, { "%s left", "%sが退出しました" },
    { "%s didn't reply", "%sから返事がありません" }, { "%s isn't taking challenges", "%sは申し込みを受けていません" },
    { "%s has version %s", "%sのバージョンは%sです" },
    { "UDP port %s could not be opened.", "UDPポート%sを開けません。" },
    { "The host plays %s, whose data isn't here.", "ホストは%sで遊んでいますが、そのデータがありません。" },
    { "The lobby can't be reached now (%s)", "今はロビーに接続できません（%s）" },
    { "This account is %s", "このアカウントは利用できません：%s" },
    { "GitHub answered %s", "GitHubの応答：%s" }, { "no answer from GitHub (%s)", "GitHubから応答がありません（%s）" },
    { "%s couldn't be written", "%sに書き込めません" }, { "%s couldn't be read", "%sを読み込めません" },
    { "%s couldn't be written (error %s)", "%sに書き込めません（エラー%s）" },
    { "%s couldn't be replaced (error %s)", "%sを置き換えられません（エラー%s）" },
    { "%s couldn't be replaced", "%sを置き換えられません" },
};

static int offered, japanese;
const char words_row[] = "LANGUAGE/言語";

/* cfj.cfg is asked here and not for every word: a page has a hundred */
void words_offer(int system_japanese) {
    const char* set = config_get("menu_language");
    offered = 1;
    japanese = set != NULL && strcmp(set, "ja") == 0 ? 1 : set != NULL && strcmp(set, "en") == 0 ? 0 : system_japanese;
}

int words_offered(void) {
    return offered;
}

int words_japanese(void) {
    return japanese;
}

void words_turn(void) {
    if (offered) {
        japanese = !japanese;
        config_set("menu_language", japanese ? "ja" : "en");
    }
}

const char* words_own(int ja_own) {
    return ja_own ? "日本語" : "ENGLISH";
}

static const char* find(const char* english) {
    size_t i;
    for (i = 0; japanese && i < sizeof ja / sizeof ja[0]; i++) {
        if (strcmp(ja[i][0], english) == 0) {
            return ja[i][1];
        }
    }
    return NULL;
}

const char* tr(const char* english) {
    const char* s = find(english);
    return s != NULL ? s : english;
}

const char* tr_in(const char* where, const char* english) {
    char key[64];
    const char* s;
    snprintf(key, sizeof key, "%s: %s", where, english);
    s = find(key);
    return s != NULL ? s : tr(english);
}

/* text's parts that stand for the %s of form; 1 when the rest of it is the same */
static int parts(const char* text, const char* form, char out[2][200]) {
    int n = 0;
    out[0][0] = out[1][0] = 0;
    for (;;) {
        const char *gap = strstr(form, "%s"), *next, *end;
        size_t len = gap != NULL ? (size_t)(gap - form) : 0;
        if (gap == NULL) {
            return strcmp(text, form) == 0;
        }
        if (n == 2 || strncmp(text, form, len) != 0) {
            return 0;
        }
        text += len, form = gap + 2;
        next = strstr(form, "%s");
        if (next == NULL) {         /* the last one: all but the form's end */
            end = strlen(text) >= strlen(form) ? text + strlen(text) - strlen(form) : NULL;
        } else {                    /* up to the words between the two */
            char between[64];
            snprintf(between, sizeof between, "%.*s", (int)(next - form), form);
            end = strstr(text, between);
        }
        if (end == NULL || end == text) {
            return 0;
        }
        snprintf(out[n++], 200, "%.*s", (int)(end - text), text);
        text = end;
    }
}

/* sentences net_over_text puts after why a match ended, each its own message; the last one first */
static const char* const added[] = { " For a long distance,", " Their input paused", " Their input stalled" };

const char* tr_said(const char* english) {
    static char out[4][500];
    static int turn;
    const char* s = find(english);
    char part[2][200];
    size_t i;
    if (s != NULL || !japanese) {
        return s != NULL ? s : english;
    }
    for (i = 0; i < sizeof added / sizeof added[0]; i++) {
        const char* more = strstr(english, added[i]);
        if (more != NULL) {
            char before[400], first[500];
            snprintf(before, sizeof before, "%.*s", (int)(more - english), english);
            snprintf(first, sizeof first, "%s", tr_said(before));
            s = tr_said(more + 1);
            turn = (turn + 1) % 4;
            snprintf(out[turn], sizeof out[turn], "%s%s", first, s);
            return out[turn];
        }
    }
    for (i = 0; i < sizeof said / sizeof said[0]; i++) {
        if (parts(english, said[i][0], part)) {
            int words = said[i][0][0] != '%';       /* a name comes first: it's never one of the menus' words */
            const char* first = words ? tr_said(part[0]) : part[0];
            turn = (turn + 1) % 4;
            snprintf(out[turn], sizeof out[turn], said[i][1], first, part[1]);
            return out[turn];
        }
    }
    return english;
}
