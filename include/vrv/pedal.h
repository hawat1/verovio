/////////////////////////////////////////////////////////////////////////////
// Name:        pedal.h
// Author:      Laurent Pugin
// Created:     2016
// Copyright (c) Authors and others. All rights reserved.
// Modified for Folio, 2026-12: OffsetSpanningInterface (startho, endho, startvo, endvo), as a hairpin has it.
// Modified for Folio, 2026-12: EndsAtNotch and StartsAtNotch, a pedal line's ends at a change (with markFixes).
/////////////////////////////////////////////////////////////////////////////

#ifndef __VRV_PEDAL_H__
#define __VRV_PEDAL_H__

#include "atts_cmn.h"
#include "atts_externalsymbols.h"
#include "atts_visual.h"
#include "controlelement.h"
#include "timeinterface.h"

namespace vrv {

class System;
//----------------------------------------------------------------------------
// Pedal
//----------------------------------------------------------------------------

/**
 * This class models the MEI <pedal> element.
 */
class Pedal : public ControlElement,
              public OffsetSpanningInterface,
              public TimeSpanningInterface,
              public AttExtSymAuth,
              public AttExtSymNames,
              public AttPedalLog,
              public AttPedalVis,
              public AttPlacementRelStaff,
              public AttVerticalGroup {
public:
    /**
     * @name Constructors, destructors, and other standard methods
     * Reset method reset all attribute classes
     */
    ///@{
    Pedal();
    virtual ~Pedal();
    Object *Clone() const override { return new Pedal(*this); }
    void Reset() override;
    std::string GetClassName() const override { return "pedal"; }
    ///@}

    /**
     * @name Getter to interfaces
     */
    ///@{
    OffsetSpanningInterface *GetOffsetSpanningInterface() override { return vrv_cast<OffsetSpanningInterface *>(this); }
    const OffsetSpanningInterface *GetOffsetSpanningInterface() const override
    {
        return vrv_cast<const OffsetSpanningInterface *>(this);
    }
    TimePointInterface *GetTimePointInterface() override { return vrv_cast<TimePointInterface *>(this); }
    const TimePointInterface *GetTimePointInterface() const override
    {
        return vrv_cast<const TimePointInterface *>(this);
    }
    TimeSpanningInterface *GetTimeSpanningInterface() override { return vrv_cast<TimeSpanningInterface *>(this); }
    const TimeSpanningInterface *GetTimeSpanningInterface() const override
    {
        return vrv_cast<const TimeSpanningInterface *>(this);
    }
    ////@}

    /**
     * @name Setter and getter of the bounce flag
     */
    ///@{
    bool EndsWithBounce() const { return m_endsWithBounce; }
    void EndsWithBounce(bool endsWithBounce) { m_endsWithBounce = endsWithBounce; }
    ///@}

    /**
     * @name Setters and getters of the notch flags (Folio)
     */
    ///@{
    /** Folio: with markFixes, this line ends at a change that starts the next piece (README "Pedal lines"). */
    bool EndsAtNotch() const { return m_endsAtNotch; }
    void EndsAtNotch(bool endsAtNotch) { m_endsAtNotch = endsAtNotch; }
    /** Folio: with markFixes, this pedal is a change, and its own line starts at the notch. */
    bool StartsAtNotch() const { return m_startsAtNotch; }
    void StartsAtNotch(bool startsAtNotch) { m_startsAtNotch = startsAtNotch; }
    ///@}

    /**
     * Get the SMuFL glyph for the pedal based on function or glyph.num
     */
    char32_t GetPedalGlyph() const;

    /**
     * Get the pedal form based on the options and corresponding attributes from <pedal> and <scoreDef>
     */
    data_PEDALSTYLE GetPedalForm(const Doc *doc, const System *system) const;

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

private:
    /**
     * Flag indicating if following pedal mark is a bounce
     */
    bool m_endsWithBounce;
    /**
     * Folio: the notch flags (see EndsAtNotch and StartsAtNotch)
     */
    bool m_endsAtNotch;
    bool m_startsAtNotch;
};

} // namespace vrv

#endif
