-- Run the packaged context against the stock list callbacks and kick dialog.
local function read(path)
    local f=assert(io.open(path,"rb"))
    local s=f:read("*a")
    f:close()
    return s
end
local function run(code,env)
    setfenv(assert(loadstring(code)),setmetatable(env,{__index=_G}))()
end
local source=read([==[@GAME@\Assets\UI\InGame\WorldView\MPList.lua]==])
local function method(name)
    return assert(source:match("function "..name.."%b()%s*.-\nend")).."\n"
end
local function noop() end
local hidden,frame,showHide,redraws=false,nil,nil,0
local list={
    IsHidden=function() return hidden end,
    SetUpdate=function(_,f) frame=f end,
    ClearUpdate=function() frame=nil end,
    SetShowHideHandler=function(_,f) showHide=f end
}
local parent={ContextPtr=list,UpdateAndSort=function() redraws=redraws+1 end}
run("local g_bRebuildMPList=false\n"..method("OnUpdate")..method("OnRemotePlayerTurnEnd")..
    method("OnRemotePlayerTurnStart")..method("ShowHideHandler")..
    assert(source:match("ContextPtr:SetShowHideHandler%b()")),parent)

local closed,kicks,resumes=true,0,0
local dialog={
    SetInputHandler=noop,SetShowHideHandler=noop,
    SetHide=function(_,b) closed=b end,IsHidden=function() return closed end,
    CallParentShowHideHandler=function(_,b)
        if not b then resumes=resumes+1 end
        showHide(b)
    end
}
local child={ContextPtr=dialog,UIManager={PopModal=noop},Mouse={eLClick=1},print=noop,
    Controls={AcceptButton={RegisterCallback=noop},CancelButton={RegisterCallback=noop}},
    LuaEvents={SetKickPlayer={Add=noop}},Matchmaking={KickPlayer=function() kicks=kicks+1 end}}
run(read([==[@GAME@\Assets\DLC\Shared\UI\InGame\Popups\ConfirmKick.lua]==]),child)
local poll,opened,shutdown,missing,errors
local path="/InGame/WorldView/MPList"
local context={
    LookUpControl=function(_,p)
        if p==missing then return nil end
        if p==path then return list end
        assert(p==path.."/ConfirmKick")
        return dialog
    end,
    SetUpdate=function(_,f) poll=f end,ClearUpdate=function() poll=nil end,
    SetShutdown=function(_,f) shutdown=f end
}
local signal={Add=function(f) assert(not opened);opened=f end,
    Remove=function(f) assert(opened==f);opened=nil end}
local request={kind="InGame",entry={enabled=true,state="ready"}}
local network=false
errors=0
run(read([==[@UI@.lua]==]),{
    PopupPriority={__Civ5ModLoader_12b7b28e_4384_4337_bdca_855387c8b75e_attach=request},
    ContextPtr=context,LuaEvents={SetKickPlayer=signal},
    Game={IsNetworkMultiPlayer=function() return network end},
    print=function() errors=errors+1 end
})
request.events.loaded()
assert(not opened)
network=true
showHide(false)
child.OnCancel()
assert(not frame) -- stock regression without the add-on
request.events.loaded()
request.events.loaded()
local function open()
    showHide(false)
    closed=false
    opened()
    poll()
    assert(poll and frame)
end
for _,close in ipairs({child.OnAccept,child.OnCancel}) do
    open()
    close()
    assert(not frame)
    poll()
    assert(frame and not poll)
    local before=redraws
    parent.OnRemotePlayerTurnEnd()
    frame()
    frame()
    assert(redraws==before+1)
    parent.OnRemotePlayerTurnStart()
    frame()
    assert(redraws==before+2)
end
assert(kicks==1 and resumes==2)
open()
hidden=true
showHide(true)
child.OnCancel()
poll()
assert(not poll and not frame)
hidden=false
for _,p in ipairs({path,path.."/ConfirmKick"}) do
    open()
    missing=p
    child.OnCancel()
    poll()
    assert(not poll and not frame)
    missing=nil
end
open()
request.entry.enabled=false
child.OnCancel()
poll()
assert(not poll and not frame)
request.entry.enabled=true
open()
child.OnCancel()
dialog.CallParentShowHideHandler=nil
poll()
assert(not poll and not frame and errors==1)
open()
local stale=poll
shutdown()
request.events.unload()
closed=true
stale()
assert(not poll and not opened and errors==1 and resumes==2)
return "PASS MPList kick, cancel, remote turns, hidden list, missing UI, disable and unload"
