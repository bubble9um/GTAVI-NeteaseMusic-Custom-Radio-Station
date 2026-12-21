// Actual cache worker and settings save, but no downloader, media or network.
static int check_cache_live(const fs::path& root) {
    const auto dir=root/L"cache";
    fs::create_directories(dir);
    const auto current=dir/L"ActiveSong1.m4a", stale=dir/L"UnusedSong1.webm",
               temp=dir/L"Staging0001.m4a.part", mine=dir/L"notes.txt", sentinel=dir/L"another.mp3",
               ne_song=dir/L"ne-123456.mp3";
    put(current,"a");fs::resize_file(current,2u<<20);
    put(stale,"b");fs::resize_file(stale,2u<<20);
    put(ne_song,"n");fs::resize_file(ne_song,2u<<20);
    put(temp,"partial");put(mine,"preserve");put(sentinel,"preserve");
    fm::yt_cache_init(root.wstring(),2048,2048);
    struct Stop { ~Stop(){fm::yt_stop();} } stop;
    const auto yt_dir=dir/L"youtube-cache", ne_dir=dir/L"netease-cache";
    REQUIRE(fs::exists(yt_dir) && fs::exists(ne_dir));
    REQUIRE(fs::exists(yt_dir/L"ActiveSong1.m4a") && fs::exists(yt_dir/L"UnusedSong1.webm"));
    REQUIRE(fs::exists(ne_dir/L"ne-123456.mp3"));
    REQUIRE(!fs::exists(current) && !fs::exists(stale) && !fs::exists(ne_song));
    REQUIRE(fs::exists(temp) && fs::exists(mine) && fs::exists(sentinel));
    fm::yt_pin_cache("ActiveSong1",true);
    auto save=[](const char *key,const char *old,const char *v){return save_option(*fm::menu::field(key),old,v);};
    REQUIRE(save("youtube_cache_mb","2048","0").empty() && g_cfg.yt_cache_mb==0);
    REQUIRE(fs::exists(yt_dir/L"UnusedSong1.webm") && !fm::yt_started() && !fm::yt_tools_ready());
    REQUIRE(save("youtube_cache_mb","0","1").empty() && g_cfg.yt_cache_mb==1);
    auto gone=[](const fs::path& p){for(int i=0;i<200 && fs::exists(p);++i) Sleep(10);return !fs::exists(p);};
    REQUIRE(gone(yt_dir/L"UnusedSong1.webm") && fs::exists(yt_dir/L"ActiveSong1.m4a") &&
            get(temp)=="partial" && get(mine)=="preserve");
    REQUIRE(save("netease_cache_mb","2048","1").empty() && g_cfg.ne_cache_mb==1);
    REQUIRE(gone(ne_dir/L"ne-123456.mp3"));
    fm::yt_pin_cache("ActiveSong1",false);
    REQUIRE(gone(yt_dir/L"ActiveSong1.m4a") && get(sentinel)=="preserve" && !fm::yt_tools_ready());
    std::cout<<"Cache: separate folders, migration, independent limits, off/on, background resizing, current song, partial downloads and unrelated files verified without network.\n";
    return 0;
}
