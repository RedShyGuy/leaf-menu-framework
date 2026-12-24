#pragma once

#include "types.h"
#include "Other/dBase.h"
#include "oml/framework/dProcess.h"
#include "ssys/st/dListNode.h"

// the base of the menus: registered in the list of the open menus while it lives.
class MenuBase : public ::Base
{
public:
    // the node of the menu in the list of the open menus
    class List : public ::ssys::st::ListNode
    {
    public:
        List() : m_pMenu(NULL) {}
        virtual ~List();

        MenuBase* m_pMenu; // 0x0C
    };

    MenuBase();
    virtual ~MenuBase();
    virtual bool CanInitialize() const;
    virtual oml::framework::Result Initialize();
    virtual void HandleInitializationResult(oml::framework::Result result);
    virtual bool CanFinalize() const;
    virtual oml::framework::Result Finalize();
    virtual void HandleFinalizationResult(oml::framework::Result result);
    virtual bool CanCalc() const;
    virtual oml::framework::Result Calc();
    virtual void HandleCalcResult(oml::framework::Result result);
    virtual oml::framework::Result Draw();
    virtual void FUN_006ab3d8();
    virtual void OnClose();
    virtual void FUN_006ab3f4(bool value);
    virtual bool FUN_006ab450();
    virtual void FUN_006ab3e0(bool value);
    virtual bool FUN_006ab440();
    virtual void FUN_006ab3fc(bool value);
    virtual bool FUN_006ab3ec();
    virtual bool FUN_00767b30();

    List m_List; // 0x14
    u8 m_Kind;   // 0x24 the argument of the process
    bool unk0;   // 0x25
    bool unk1;   // 0x26
    bool unk2;   // 0x27
};
ASSERT_SIZE(MenuBase, 0x28);
