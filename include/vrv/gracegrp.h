/////////////////////////////////////////////////////////////////////////////
// Name:        gracegrp.h
// Author:      Klaus Rettinghaus
// Created:     2018
// Copyright (c) Authors and others. All rights reserved.
// Modified for Folio, 2026-12-19: anchor an after-grace to its preceding alignment through justification.
/////////////////////////////////////////////////////////////////////////////

#ifndef __VRV_GRACEGRP_H__
#define __VRV_GRACEGRP_H__

#include "atts_cmn.h"
#include "layerelement.h"

namespace vrv {

//----------------------------------------------------------------------------
// GraceGrp
//----------------------------------------------------------------------------

class GraceGrp : public LayerElement, public AttColor, public AttGraced, public AttGraceGrpLog {
public:
    /**
     * @name Constructors, destructors, and other standard methods
     * Reset method reset all attribute classes
     */
    ///@{
    GraceGrp();
    virtual ~GraceGrp();
    Object *Clone() const override { return new GraceGrp(*this); }
    void Reset() override;
    std::string GetClassName() const override { return "graceGrp"; }
    ///@}

    /**
     * Add childElement to a element.
     */
    bool IsSupportedChild(ClassId classId) override;

    // The preceding alignment belongs to this layout pass. Keep its
    // offset so justification can widen the space after the ornament.
    void SetAnchor(const Alignment *alignment, int offset)
    {
        m_anchor = alignment;
        m_anchorOffset = offset;
    }
    int GetAnchorShift(int x) const;

    //----------//
    // Functors //
    //----------//

    /**
     * Interface for class functor visitation
     */
    ///@{
    FunctorCode Accept(Functor &functor) override;
    FunctorCode Accept(ConstFunctor &functor) const override;
    FunctorCode AcceptEnd(Functor &functor) override;
    FunctorCode AcceptEnd(ConstFunctor &functor) const override;
    ///@}

protected:
    //
private:
    //
public:
    //
private:
    const Alignment *m_anchor = nullptr;
    int m_anchorOffset = 0;
};

} // namespace vrv

#endif
