package org.thinkerwim.finalcut;

import android.content.Context;
import android.view.MotionEvent;
import android.view.inputmethod.InputMethodManager;
import org.libsdl.app.SDLActivity;

// The Android shell of a FINAL CUT app
public class FinalCutActivity extends SDLActivity
{
  @Override
  protected String[] getLibraries()
  {
    return new String[] { "main" };  // SDL3, SDL3_ttf and FINAL CUT are in libmain.so
  }

  @Override
  protected String getMainFunction()
  {
    return "finalcut_android_main";  // See android_main.cpp
  }

  private float downX;
  private float downY;

  @Override
  public boolean dispatchTouchEvent(MotionEvent event)
  {
    if ( event.getActionMasked() == MotionEvent.ACTION_DOWN )
    {
      downX = event.getX();
      downY = event.getY();
    }

    final float slop = 12 * getResources().getDisplayMetrics().density;
    final boolean tap = event.getActionMasked() == MotionEvent.ACTION_UP
      && Math.abs(event.getX() - downX) < slop
      && Math.abs(event.getY() - downY) < slop;  // Not a swipe
    final boolean handled = super.dispatchTouchEvent(event);

    // An input field is active, but the user may have closed the keyboard
    // with its own button (SDL does not notice that): show it again.
    // This does nothing if the keyboard is already visible.
    if ( tap && mScreenKeyboardShown && mTextEdit != null )
    {
      InputMethodManager imm = (InputMethodManager)
        getSystemService(Context.INPUT_METHOD_SERVICE);
      imm.showSoftInput(mTextEdit, 0);
    }

    return handled;
  }

  @Override
  protected void onDestroy()
  {
    final boolean finished = isFinishing();
    super.onDestroy();

    if ( finished )
      System.exit(0);  // Start the next time with a clean process
  }
}
